import mqtt from "mqtt";
import readline from "node:readline";
import { pathToFileURL } from "node:url";

const round1 = (n) => Math.round(n * 10) / 10;
const round2 = (n) => Math.round(n * 100) / 100;
const clamp = (n, min, max) => Math.min(max, Math.max(min, n));

export function getBreathPhase(elapsedSec, pattern) {
  if (pattern === "4-4-4-4") {
    const pos = elapsedSec % 16;
    if (pos < 4) return "INHALE";
    if (pos < 8) return "HOLD_IN";
    if (pos < 12) return "EXHALE";
    return "HOLD_OUT";
  }
  return elapsedSec % 10 < 4 ? "INHALE" : "EXHALE";
}

export function createSimulator({
  deviceId = "asha-01",
  mode = "demo",
  sessionDurationSec = 20,
  calibrationDurationSec = 10,
  jitter = () => (Math.random() - 0.5) * 2,
} = {}) {
  const demoStages = [
    { state: "CALM", duration: 10 },
    { state: "ACTIVE_EXERCISE", duration: 10 },
    { state: "ELEVATED", duration: 6 },
    { state: "HIGH_STRESS", duration: 8 },
    { state: "HAPTIC_BREATHING", duration: sessionDurationSec, triggerType: "AUTO" },
  ];

  const sim = {
    deviceId,
    mode,
    state: mode === "escalation" ? "HIGH_STRESS" : "CALM",
    demoIndex: 0,
    stateTick: 0,
    sessionCount: 0,
    offline: false,
    pwmIntensity: 80,
    breathPattern: "4-6",
    baselineBpm: 76.0,
    baselineRmssd: 42.0,
    thresholdBpm: 90.0,
    thresholdRmssd: 30.0,
    bpm: 75.0,
    rmssd: 43.0,
    accelMag: 0.03,
    activeSession: null,
  };

  function startSession(triggerType) {
    sim.state = "HAPTIC_BREATHING";
    sim.stateTick = 0;
    sim.activeSession = {
      triggerType,
      bpmBefore: round1(sim.bpm),
      rmssdBefore: round1(sim.rmssd),
      durationSec: sessionDurationSec,
    };
  }

  function startCalibration() {
    sim.state = "CALIBRATING";
    sim.stateTick = 0;
    sim.activeSession = null;
  }

  function pressAdaptiveButton() {
    // Nudge personal thresholds toward the current stressed reading and start manual breathing
    sim.thresholdBpm = round1(clamp((sim.thresholdBpm + sim.bpm) / 2, 72, 130));
    sim.thresholdRmssd = round1(clamp((sim.thresholdRmssd + sim.rmssd) / 2, 15, 65));
    startSession("MANUAL");
  }

  function applyCommand(cmd) {
    if (!cmd || typeof cmd !== "object") return { applied: false };
    if (typeof cmd.pwm_intensity === "number" && Number.isFinite(cmd.pwm_intensity)) {
      sim.pwmIntensity = Math.round(clamp(cmd.pwm_intensity, 0, 100));
    }
    if (cmd.breath_pattern === "4-6" || cmd.breath_pattern === "4-4-4-4") {
      sim.breathPattern = cmd.breath_pattern;
    }
    if (cmd.recalibrate_baseline === true) {
      startCalibration();
    } else if (cmd.trigger_relaxation === true) {
      startSession("REMOTE");
    }
    return {
      applied: true,
      pwmIntensity: sim.pwmIntensity,
      breathPattern: sim.breathPattern,
      state: sim.state,
    };
  }

  function setState(nextState) {
    if (nextState === "HAPTIC_BREATHING") {
      startSession("MANUAL");
      return;
    }
    if (nextState === "CALIBRATING") {
      startCalibration();
      return;
    }
    sim.state = nextState;
    sim.stateTick = 0;
    sim.activeSession = null;
  }

  function step(nowSec = Math.floor(Date.now() / 1000)) {
    if (sim.offline) return { telemetry: null, session: null };

    let completedSession = null;
    const j = jitter();

    switch (sim.state) {
      case "CALIBRATING": {
        sim.bpm = round1(74 + j * 1.5);
        sim.rmssd = round1(44 + j * 2.0);
        sim.accelMag = round2(Math.abs(0.02 + j * 0.01));
        if (sim.stateTick + 1 >= calibrationDurationSec) {
          sim.baselineBpm = round1(sim.bpm);
          sim.baselineRmssd = round1(sim.rmssd);
          sim.thresholdBpm = round1(sim.baselineBpm + 12.0);
          sim.thresholdRmssd = round1(Math.max(18.0, sim.baselineRmssd * 0.72));
          sim.state = "CALM";
          sim.stateTick = 0;
          if (sim.mode === "demo") sim.demoIndex = 0;
        }
        break;
      }
      case "CALM": {
        sim.bpm = round1(sim.baselineBpm + j * 2.0);
        sim.rmssd = round1(sim.baselineRmssd + j * 3.0);
        sim.accelMag = round2(Math.abs(0.03 + j * 0.02));
        break;
      }
      case "ACTIVE_EXERCISE": {
        // High BPM caused by motion -> motion gating keeps haptic OFF
        sim.bpm = round1(118 + j * 3.5);
        sim.rmssd = round1(26 + j * 2.0);
        sim.accelMag = round2(clamp(0.62 + j * 0.14, 0.35, 1.2));
        break;
      }
      case "ELEVATED": {
        sim.bpm = round1(sim.thresholdBpm - 2.5 + j * 1.8);
        sim.rmssd = round1(sim.thresholdRmssd + 2.0 + j * 1.5);
        sim.accelMag = round2(Math.abs(0.04 + j * 0.015));
        break;
      }
      case "HIGH_STRESS": {
        sim.bpm = round1(sim.thresholdBpm + 8.5 + j * 2.2);
        sim.rmssd = round1(Math.max(14, sim.thresholdRmssd - 7.5 + j * 1.8));
        sim.accelMag = round2(Math.abs(0.04 + j * 0.015));
        break;
      }
      case "HAPTIC_BREATHING": {
        if (!sim.activeSession) startSession("AUTO");
        const progress = clamp((sim.stateTick + 1) / sim.activeSession.durationSec, 0, 1);
        const targetBpm = sim.baselineBpm + 3.0;
        const targetRmssd = sim.baselineRmssd - 2.0;
        sim.bpm = round1(
          sim.activeSession.bpmBefore + (targetBpm - sim.activeSession.bpmBefore) * progress + j * 1.0,
        );
        sim.rmssd = round1(
          sim.activeSession.rmssdBefore +
            (targetRmssd - sim.activeSession.rmssdBefore) * progress +
            j * 1.2,
        );
        sim.accelMag = round2(Math.abs(0.03 + j * 0.01));
        break;
      }
      default:
        break;
    }

    const hapticActive = sim.state === "HAPTIC_BREATHING";
    const breathPhase = hapticActive ? getBreathPhase(sim.stateTick, sim.breathPattern) : "NONE";
    const motionState = sim.accelMag >= 0.25 ? "MOVING" : "STILL";

    const telemetry = {
      device_id: sim.deviceId,
      timestamp: nowSec,
      bpm: sim.bpm,
      rmssd: sim.rmssd,
      accel_mag: sim.accelMag,
      motion_state: motionState,
      stress_level: sim.state,
      personal_threshold_bpm: sim.thresholdBpm,
      personal_threshold_rmssd: sim.thresholdRmssd,
      haptic_active: hapticActive,
      breath_phase: breathPhase,
    };

    sim.stateTick += 1;

    if (hapticActive && sim.activeSession && sim.stateTick >= sim.activeSession.durationSec) {
      sim.sessionCount += 1;
      const bpmAfter = round1(sim.bpm);
      const rmssdAfter = round1(sim.rmssd);
      completedSession = {
        device_id: sim.deviceId,
        session_id: `sess-${String(sim.sessionCount).padStart(3, "0")}-${nowSec % 10000}`,
        trigger_type: sim.activeSession.triggerType,
        duration_sec: sim.activeSession.durationSec,
        bpm_before: sim.activeSession.bpmBefore,
        bpm_after: bpmAfter,
        rmssd_before: sim.activeSession.rmssdBefore,
        rmssd_after: rmssdAfter,
        recovery_delta_bpm: round1(bpmAfter - sim.activeSession.bpmBefore),
        recovery_delta_rmssd: round1(rmssdAfter - sim.activeSession.rmssdBefore),
      };
      sim.activeSession = null;
      sim.state = "CALM";
      sim.stateTick = 0;
      if (sim.mode === "demo") sim.demoIndex = 0;
    } else if (sim.mode === "demo" && sim.state !== "CALIBRATING" && sim.state !== "HAPTIC_BREATHING") {
      const currentStage = demoStages[sim.demoIndex];
      if (currentStage && sim.stateTick >= currentStage.duration) {
        sim.demoIndex = (sim.demoIndex + 1) % demoStages.length;
        const nextStage = demoStages[sim.demoIndex];
        if (nextStage.state === "HAPTIC_BREATHING") {
          startSession(nextStage.triggerType || "AUTO");
        } else {
          sim.state = nextStage.state;
          sim.stateTick = 0;
        }
      }
    }

    return { telemetry, session: completedSession };
  }

  return {
    sim,
    step,
    applyCommand,
    setState,
    pressAdaptiveButton,
    toggleOffline: () => {
      sim.offline = !sim.offline;
      return sim.offline;
    },
  };
}

function parseCliArgs(argv) {
  const args = {
    mode: "demo",
    broker: process.env.MQTT_BROKER_URL || "wss://broker.emqx.io:8084/mqtt",
    prefix: process.env.MQTT_PREFIX || "asha-its",
    deviceId: process.env.DEVICE_ID || "asha-01",
    sessionDurationSec: 20,
  };
  for (const raw of argv) {
    if (raw.startsWith("--mode=")) args.mode = raw.slice(7);
    if (raw.startsWith("--broker=")) args.broker = raw.slice(9);
    if (raw.startsWith("--prefix=")) args.prefix = raw.slice(9);
    if (raw.startsWith("--device=")) args.deviceId = raw.slice(9);
    if (raw.startsWith("--session-sec=")) {
      const sec = Number(raw.slice(14));
      if (Number.isFinite(sec) && sec >= 5) args.sessionDurationSec = Math.round(sec);
    }
  }
  return args;
}

function runCli() {
  const cfg = parseCliArgs(process.argv.slice(2));
  const telemetryTopic = `${cfg.prefix}/${cfg.deviceId}/telemetry`;
  const sessionTopic = `${cfg.prefix}/${cfg.deviceId}/session`;
  const commandTopic = `${cfg.prefix}/${cfg.deviceId}/command`;

  const controller = createSimulator({
    deviceId: cfg.deviceId,
    mode: cfg.mode,
    sessionDurationSec: cfg.sessionDurationSec,
  });

  console.log(`[ASHA Mock] Broker : ${cfg.broker}`);
  console.log(`[ASHA Mock] Device : ${cfg.deviceId} (mode=${cfg.mode})`);
  console.log(`[ASHA Mock] Topics : ${telemetryTopic} | ${sessionTopic} | ${commandTopic}`);

  const client = mqtt.connect(cfg.broker, {
    clientId: `asha-mock-${cfg.deviceId}-${Math.random().toString(16).slice(2, 6)}`,
    clean: true,
    reconnectPeriod: 3000,
  });

  client.on("connect", () => {
    console.log("[ASHA Mock] Connected to MQTT broker.");
    client.subscribe(commandTopic, (err) => {
      if (err) console.error("[ASHA Mock] Subscribe error:", err.message);
      else console.log(`[ASHA Mock] Listening for commands on ${commandTopic}`);
    });
  });

  client.on("error", (err) => {
    console.error("[ASHA Mock] MQTT error:", err.message);
  });

  client.on("message", (topic, payload) => {
    if (topic !== commandTopic) return;
    try {
      const cmd = JSON.parse(payload.toString("utf8"));
      const res = controller.applyCommand(cmd);
      console.log("[ASHA Mock] Command received:", JSON.stringify(cmd), "->", JSON.stringify(res));
    } catch (err) {
      console.warn("[ASHA Mock] Invalid command JSON:", err.message);
    }
  });

  if (cfg.mode === "interactive" && process.stdin.isTTY) {
    readline.emitKeypressEvents(process.stdin);
    process.stdin.setRawMode(true);
    console.log(
      "[ASHA Mock] Keys: [1]Calm [2]Exercise [3]Elevated [4]Stress [5]Haptic [6]Calibrate [a]AdaptiveBtn [o]Offline [q]Quit",
    );
    process.stdin.on("keypress", (_, key) => {
      if (!key) return;
      if (key.ctrl && key.name === "c") process.exit(0);
      switch (key.name) {
        case "1": controller.setState("CALM"); break;
        case "2": controller.setState("ACTIVE_EXERCISE"); break;
        case "3": controller.setState("ELEVATED"); break;
        case "4": controller.setState("HIGH_STRESS"); break;
        case "5": controller.setState("HAPTIC_BREATHING"); break;
        case "6": controller.setState("CALIBRATING"); break;
        case "a":
          controller.pressAdaptiveButton();
          console.log("[ASHA Mock] Adaptive button pressed -> thresholds updated.");
          break;
        case "o":
          console.log(`[ASHA Mock] Offline mode: ${controller.toggleOffline() ? "ON (paused)" : "OFF (resumed)"}`);
          break;
        case "q":
          client.end();
          process.exit(0);
          break;
        default:
          break;
      }
    });
  }

  const timer = setInterval(() => {
    if (!client.connected) return;
    const { telemetry, session } = controller.step();
    if (telemetry) {
      client.publish(telemetryTopic, JSON.stringify(telemetry));
      console.log(
        `[TX] ${telemetry.stress_level.padEnd(16)} BPM=${telemetry.bpm} RMSSD=${telemetry.rmssd} ` +
          `ACC=${telemetry.accel_mag}(${telemetry.motion_state}) HAPTIC=${telemetry.haptic_active ? telemetry.breath_phase : "OFF"}`,
      );
    }
    if (session) {
      client.publish(sessionTopic, JSON.stringify(session));
      console.log(
        `[SESSION] ${session.session_id} (${session.trigger_type}) ` +
          `ΔBPM=${session.recovery_delta_bpm} ΔRMSSD=+${session.recovery_delta_rmssd}`,
      );
    }
  }, 1000);

  process.on("SIGINT", () => {
    clearInterval(timer);
    client.end();
    process.exit(0);
  });
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  runCli();
}
