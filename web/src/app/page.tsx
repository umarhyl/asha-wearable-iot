"use client";

import { useCallback, useEffect, useRef, useState } from "react";
import { useAshaMqtt } from "@/hooks/useAshaMqtt";
import { StatusHeader } from "@/components/StatusHeader";
import { LiveMetricsCards } from "@/components/LiveMetricsCards";
import { RadialGaugeCard } from "@/components/RadialGaugeCard";
import { DualLineChartCard } from "@/components/DualLineChartCard";
import { GroupedBarChartCard } from "@/components/GroupedBarChartCard";
import { DonutChartCard } from "@/components/DonutChartCard";
import { TelemetryCharts } from "@/components/TelemetryCharts";
import { ControlPanel } from "@/components/ControlPanel";
import { EscalationBanner } from "@/components/EscalationBanner";
import { RecoveryAnalytics } from "@/components/RecoveryAnalytics";

type ActiveTab = "overview" | "telemetry" | "control" | "recovery" | "alerts";

const TABS: { id: ActiveTab; label: string; title: string; description: string }[] = [
  {
    id: "overview",
    label: "Ringkasan",
    title: "Ringkasan",
    description: "Detak jantung, HRV, sesi napas, dan sebaran status dalam satu layar.",
  },
  {
    id: "telemetry",
    label: "Telemetri",
    title: "Telemetri langsung",
    description: "BPM dan RMSSD per paket, dibandingkan dengan ambang personal.",
  },
  {
    id: "control",
    label: "Kontrol haptik",
    title: "Kontrol haptik",
    description: "Kirim intensitas motor, pola napas, relaksasi, atau kalibrasi ulang ke gelang.",
  },
  {
    id: "recovery",
    label: "Recovery",
    title: "Recovery delta",
    description: "Perubahan BPM dan RMSSD sebelum dan sesudah tiap sesi napas haptik.",
  },
  {
    id: "alerts",
    label: "Eskalasi",
    title: "Eskalasi alert",
    description: "Notifikasi Telegram/Discord saat stres tinggi tidak turun.",
  },
];

export default function DashboardPage() {
  const {
    brokerUrl,
    prefix,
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
  } = useAshaMqtt();

  const [activeTab, setActiveTab] = useState<ActiveTab>("overview");
  const [menuOpen, setMenuOpen] = useState(false);
  const menuButtonRef = useRef<HTMLButtonElement>(null);
  const firstNavRef = useRef<HTMLButtonElement>(null);

  const closeMenu = useCallback(() => {
    setMenuOpen(false);
    menuButtonRef.current?.focus();
  }, []);

  useEffect(() => {
    if (!menuOpen) return;
    firstNavRef.current?.focus();
    const onKey = (e: KeyboardEvent) => {
      if (e.key === "Escape") closeMenu();
    };
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, [menuOpen, closeMenu]);

  // Commands are not retained, so an offline device would never receive them.
  const commandBlockedReason =
    brokerStatus !== "connected"
      ? "Broker MQTT belum tersambung"
      : !isDeviceOnline
        ? "Perangkat offline, perintah tidak akan diterima"
        : null;

  const tab = TABS.find((t) => t.id === activeTab) ?? TABS[0];

  const navHint = (id: ActiveTab): string | null => {
    if (id === "recovery" && sessions.length > 0) return String(sessions.length);
    if (id === "alerts" && highStressSec > 0) return `${highStressSec} dtk`;
    return null;
  };

  const controlPanel = (
    <ControlPanel
      disabledReason={commandBlockedReason}
      lastCommandAt={lastCommandAt}
      onSendCommand={sendCommand}
    />
  );
  const escalation = (
    <EscalationBanner
      highStressSec={highStressSec}
      escalationLimitSec={escalationLimitSec}
      lastAlert={lastAlert}
      onSendTestAlert={sendTestAlert}
    />
  );

  return (
    <div className="flex min-h-screen flex-col">
      <StatusHeader
        brokerUrl={brokerUrl}
        prefix={prefix}
        deviceId={deviceId}
        onDeviceIdChange={setDeviceId}
        brokerStatus={brokerStatus}
        isDeviceOnline={isDeviceOnline}
        demoMode={demoMode}
        onDemoModeChange={setDemoMode}
        menuOpen={menuOpen}
        onMenuToggle={() => (menuOpen ? closeMenu() : setMenuOpen(true))}
        menuButtonRef={menuButtonRef}
      />

      <div className="flex flex-1">
        {menuOpen && (
          <button
            type="button"
            aria-label="Tutup menu"
            onClick={closeMenu}
            className="fixed inset-0 z-30 bg-[#0F172A]/30 lg:hidden"
          />
        )}

        <aside
          id="asha-nav"
          className={`fixed inset-y-0 left-0 z-50 w-60 overflow-y-auto bg-[var(--shell-rail)] px-3 pb-4 pt-4 lg:static lg:z-auto lg:block lg:w-52 lg:shrink-0 lg:overflow-visible lg:pt-6 ${
            menuOpen ? "block" : "hidden"
          }`}
        >
          <div className="lg:sticky lg:top-24">
          <button
            type="button"
            onClick={closeMenu}
            className="mb-3 min-h-11 w-full rounded-lg border border-[#8FB6DD] px-3 text-left text-sm font-semibold text-[var(--ink)] hover:bg-white/45 active:bg-white/70 focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[var(--ink)] lg:hidden"
          >
            Tutup menu
          </button>
          <nav aria-label="Bagian dashboard">
            <ul className="flex flex-col gap-1">
              {TABS.map((t, i) => {
                const active = t.id === activeTab;
                const hint = navHint(t.id);
                return (
                  <li key={t.id}>
                    <button
                      ref={i === 0 ? firstNavRef : undefined}
                      type="button"
                      aria-current={active ? "page" : undefined}
                      onClick={() => {
                        setActiveTab(t.id);
                        if (menuOpen) closeMenu();
                      }}
                      className={`flex min-h-11 w-full items-center justify-between rounded-lg px-3 text-left text-sm focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[var(--ink)] ${
                        active
                          ? "bg-white font-semibold text-[var(--action)]"
                          : "font-medium text-[var(--ink)] hover:bg-white/45 active:bg-white/70"
                      }`}
                    >
                      {t.label}
                      {hint && (
                        <span className="font-mono-num rounded bg-[#0F172A]/10 px-1.5 text-[11px] text-[var(--ink)]">
                          {hint}
                        </span>
                      )}
                    </button>
                  </li>
                );
              })}
            </ul>
          </nav>
          <p className="mt-6 border-t border-[#8FB6DD] px-3 pt-4 text-[11px] leading-relaxed text-[#1E293B]">
            Prototipe IoT wellness pribadi, bukan alat diagnosis klinis.
          </p>
          </div>
        </aside>

        <main className="min-w-0 flex-1 px-4 py-5 sm:px-6 lg:px-8">
          <div className="mx-auto flex max-w-6xl flex-col gap-5">
            <div>
              <h2 className="text-xl font-bold tracking-tight text-[var(--ink)]">{tab.title}</h2>
              <p className="mt-0.5 text-sm text-[var(--ink-2)]">{tab.description}</p>
            </div>

            {activeTab === "overview" && (
              <>
                <div className="grid grid-cols-1 gap-5 lg:grid-cols-12">
                  <div className="lg:col-span-4">
                    <RadialGaugeCard latest={latest} isDeviceOnline={isDeviceOnline} />
                  </div>
                  <div className="lg:col-span-8">
                    <DualLineChartCard history={history} latest={latest} />
                  </div>
                  <div className="lg:col-span-8">
                    <GroupedBarChartCard sessions={sessions} />
                  </div>
                  <div className="lg:col-span-4">
                    <DonutChartCard history={history} />
                  </div>
                </div>
                <LiveMetricsCards latest={latest} isDeviceOnline={isDeviceOnline} />
              </>
            )}

            {activeTab === "telemetry" && (
              <>
                <LiveMetricsCards latest={latest} isDeviceOnline={isDeviceOnline} />
                <TelemetryCharts history={history} latest={latest} />
              </>
            )}

            {activeTab === "control" && (
              <div className="grid grid-cols-1 items-start gap-5 lg:grid-cols-12">
                <div className="lg:col-span-8">{controlPanel}</div>
                <div className="lg:col-span-4">
                  <RadialGaugeCard latest={latest} isDeviceOnline={isDeviceOnline} />
                </div>
              </div>
            )}

            {activeTab === "recovery" && <RecoveryAnalytics sessions={sessions} />}

            {activeTab === "alerts" && (
              <div className="grid grid-cols-1 items-start gap-5 lg:grid-cols-12">
                <div className="lg:col-span-7">{escalation}</div>
                <div className="lg:col-span-5">
                  <DonutChartCard history={history} />
                </div>
              </div>
            )}
          </div>
        </main>
      </div>
    </div>
  );
}
