"use client";

import { useCallback, useEffect, useRef, useState } from "react";
import mqtt, { type MqttClient } from "mqtt";
import type {
  AlertResponse,
  CommandPayload,
  SessionPayload,
  StoredSession,
  TelemetryPayload,
  TelemetryPoint,
} from "@/types/asha";

export type BrokerStatus = "connecting" | "connected" | "reconnecting" | "disconnected";

const DEFAULT_BROKER =
  process.env.NEXT_PUBLIC_MQTT_BROKER_URL || "wss://broker.emqx.io:8084/mqtt";
const DEFAULT_PREFIX = process.env.NEXT_PUBLIC_MQTT_PREFIX || "asha-its";
const DEFAULT_DEVICE = process.env.NEXT_PUBLIC_DEVICE_ID || "asha-01";
const HEARTBEAT_TIMEOUT_MS = 5000;
const MAX_HISTORY_POINTS = 90;

function isTelemetryPayload(raw: unknown): raw is TelemetryPayload {
  if (!raw || typeof raw !== "object") return false;
  const r = raw as Record<string, unknown>;
  return (
    typeof r.device_id === "string" &&
    typeof r.bpm === "number" &&
    Number.isFinite(r.bpm) &&
    typeof r.rmssd === "number" &&
    Number.isFinite(r.rmssd) &&
    typeof r.accel_mag === "number" &&
    Number.isFinite(r.accel_mag) &&
    typeof r.stress_level === "string"
  );
}

export function useAshaMqtt() {
  const [deviceId, setDeviceId] = useState(DEFAULT_DEVICE);
  const [brokerStatus, setBrokerStatus] = useState<BrokerStatus>("connecting");
  const [isDeviceOnline, setIsDeviceOnline] = useState(false);
  const [latest, setLatest] = useState<TelemetryPayload | null>(null);
  const [history, setHistory] = useState<TelemetryPoint[]>([]);
  const [sessions, setSessions] = useState<StoredSession[]>([]);
  const [demoMode, setDemoMode] = useState(true);
  const [highStressSec, setHighStressSec] = useState(0);
  const [lastAlert, setLastAlert] = useState<AlertResponse | null>(null);
  const [lastCommandAt, setLastCommandAt] = useState<string | null>(null);

  const clientRef = useRef<MqttClient | null>(null);
  const lastSeenRef = useRef<number>(0);
  const highStressStartRef = useRef<number | null>(null);
  const alertSentRef = useRef<boolean>(false);
  const demoModeRef = useRef<boolean>(demoMode);
  const latestRef = useRef<TelemetryPayload | null>(null);

  useEffect(() => {
    demoModeRef.current = demoMode;
  }, [demoMode]);

  const escalationLimitSec = demoMode ? 20 : 180;

  const refreshSessions = useCallback(async () => {
    try {
      const resp = await fetch("/api/sessions", { cache: "no-store" });
      if (!resp.ok) return;
      const data = (await resp.json()) as { sessions?: StoredSession[] };
      if (Array.isArray(data.sessions)) {
        setSessions(data.sessions);
      }
    } catch {
      // keep existing UI state if local API temporarily unreachable
    }
  }, []);

  useEffect(() => {
    void refreshSessions();
  }, [refreshSessions]);

  const triggerAlert = useCallback(
    async (payload: {
      device_id: string;
      duration_sec: number;
      bpm: number;
      rmssd: number;
      stress_level: string;
      is_test?: boolean;
    }) => {
      try {
        const resp = await fetch("/api/alert", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify(payload),
        });
        const data = (await resp.json()) as AlertResponse;
        setLastAlert(data);
        return data;
      } catch {
        const fallback: AlertResponse = {
          delivered: false,
          reason: "REQUEST_FAILED",
          channels: [],
          sent_at: new Date().toISOString(),
        };
        setLastAlert(fallback);
        return fallback;
      }
    },
    [],
  );

  useEffect(() => {
    const telemetryTopic = `${DEFAULT_PREFIX}/${deviceId}/telemetry`;
    const sessionTopic = `${DEFAULT_PREFIX}/${deviceId}/session`;

    setBrokerStatus("connecting");
    setIsDeviceOnline(false);
    setLatest(null);
    setHistory([]);
    lastSeenRef.current = 0;
    highStressStartRef.current = null;
    alertSentRef.current = false;
    setHighStressSec(0);

    const client = mqtt.connect(DEFAULT_BROKER, {
      clientId: `asha-web-${Math.random().toString(16).slice(2, 10)}`,
      clean: true,
      reconnectPeriod: 3000,
    });
    clientRef.current = client;

    client.on("connect", () => {
      setBrokerStatus("connected");
      client.subscribe([telemetryTopic, sessionTopic]);
    });

    client.on("reconnect", () => setBrokerStatus("reconnecting"));
    client.on("close", () => setBrokerStatus("disconnected"));
    client.on("offline", () => setBrokerStatus("disconnected"));

    client.on("message", (topic, buffer) => {
      let parsed: unknown;
      try {
        parsed = JSON.parse(buffer.toString("utf8"));
      } catch {
        return;
      }

      if (topic === telemetryTopic && isTelemetryPayload(parsed)) {
        const now = Date.now();
        lastSeenRef.current = now;
        latestRef.current = parsed;
        setIsDeviceOnline(true);
        setLatest(parsed);

        const timeLabel = new Date(now).toLocaleTimeString("id-ID", { hour12: false });
        setHistory((prev) => [...prev.slice(-(MAX_HISTORY_POINTS - 1)), { ...parsed, timeLabel }]);

        if (parsed.stress_level === "HIGH_STRESS") {
          if (highStressStartRef.current === null) {
            highStressStartRef.current = now;
            alertSentRef.current = false;
          }
          const elapsed = Math.floor((now - highStressStartRef.current) / 1000);
          setHighStressSec(elapsed);

          const limit = demoModeRef.current ? 20 : 180;
          if (elapsed >= limit && !alertSentRef.current) {
            alertSentRef.current = true;
            void triggerAlert({
              device_id: parsed.device_id,
              duration_sec: elapsed,
              bpm: parsed.bpm,
              rmssd: parsed.rmssd,
              stress_level: parsed.stress_level,
            });
          }
        } else {
          highStressStartRef.current = null;
          alertSentRef.current = false;
          setHighStressSec(0);
        }
        return;
      }

      if (topic === sessionTopic && parsed && typeof parsed === "object") {
        const sessionPayload = parsed as SessionPayload;
        void fetch("/api/sessions", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify(sessionPayload),
        })
          .then((r) => (r.ok ? r.json() : null))
          .then((res: { session?: StoredSession } | null) => {
            if (!res?.session) return;
            const saved = res.session;
            setSessions((prev) => {
              const exists = prev.some(
                (s) => s.device_id === saved.device_id && s.session_id === saved.session_id,
              );
              return exists ? prev : [saved, ...prev];
            });
          })
          .catch(() => {});
      }
    });

    const watchdog = setInterval(() => {
      const online = lastSeenRef.current > 0 && Date.now() - lastSeenRef.current <= HEARTBEAT_TIMEOUT_MS;
      setIsDeviceOnline(online);
      if (!online) {
        highStressStartRef.current = null;
        alertSentRef.current = false;
        setHighStressSec(0);
      }
    }, 1000);

    return () => {
      clearInterval(watchdog);
      client.end(true);
      clientRef.current = null;
    };
  }, [deviceId, triggerAlert]);

  const sendCommand = useCallback(
    (cmd: CommandPayload) => {
      const client = clientRef.current;
      if (!client || !client.connected) return false;
      const topic = `${DEFAULT_PREFIX}/${deviceId}/command`;
      client.publish(topic, JSON.stringify(cmd));
      setLastCommandAt(new Date().toLocaleTimeString("id-ID", { hour12: false }));
      return true;
    },
    [deviceId],
  );

  const sendTestAlert = useCallback(() => {
    const cur = latestRef.current;
    return triggerAlert({
      device_id: deviceId,
      duration_sec: highStressSec || escalationLimitSec,
      bpm: cur?.bpm ?? 98.4,
      rmssd: cur?.rmssd ?? 21.5,
      stress_level: cur?.stress_level ?? "HIGH_STRESS",
      is_test: true,
    });
  }, [deviceId, escalationLimitSec, highStressSec, triggerAlert]);

  return {
    brokerUrl: DEFAULT_BROKER,
    prefix: DEFAULT_PREFIX,
    deviceId,
    setDeviceId,
    brokerStatus,
    isDeviceOnline,
    latest,
    history,
    sessions,
    demoMode,
    setDemoMode,
    highStressSec,
    escalationLimitSec,
    lastAlert,
    lastCommandAt,
    sendCommand,
    sendTestAlert,
    refreshSessions,
  };
}
