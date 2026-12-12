"use client";

import { useState } from "react";
import {
  Activity,
  AlertTriangle,
  Flame,
  LayoutDashboard,
  Radio,
  Sliders,
  History,
  Menu,
  X,
  Volume2,
} from "lucide-react";
import { useAshaMqtt } from "@/hooks/useAshaMqtt";
import { StatusHeader } from "@/components/StatusHeader";
import { LiveMetricsCards } from "@/components/LiveMetricsCards";
import { RadialGaugeCard } from "@/components/RadialGaugeCard";
import { DualLineChartCard } from "@/components/DualLineChartCard";
import { GroupedBarChartCard } from "@/components/GroupedBarChartCard";
import { DonutChartCard } from "@/components/DonutChartCard";
import { ControlPanel } from "@/components/ControlPanel";
import { EscalationBanner } from "@/components/EscalationBanner";
import { RecoveryAnalytics } from "@/components/RecoveryAnalytics";

const BROKER_URL =
  process.env.NEXT_PUBLIC_MQTT_BROKER_URL ?? "wss://broker.emqx.io:8084/mqtt";
const TOPIC_PREFIX = process.env.NEXT_PUBLIC_MQTT_PREFIX ?? "asha-its";
const DEFAULT_DEVICE_ID = process.env.NEXT_PUBLIC_DEVICE_ID ?? "asha-01";

type ActiveTab = "overview" | "metrics" | "control" | "recovery" | "alerts";

export default function Home() {
  const [deviceId, setDeviceId] = useState(DEFAULT_DEVICE_ID);
  const [demoMode, setDemoMode] = useState(false);
  const [activeTab, setActiveTab] = useState<ActiveTab>("overview");
  const [mobileMenuOpen, setMobileMenuOpen] = useState(false);

  const {
    brokerStatus,
    isDeviceOnline,
    latest,
    history,
    sessions,
    highStressSec,
    lastAlert,
    lastCommandAt,
    sendCommand,
    sendTestAlert,
  } = useAshaMqtt({
    brokerUrl: BROKER_URL,
    prefix: TOPIC_PREFIX,
    deviceId,
    heartbeatTimeoutMs: 5000,
    historyLimit: 90,
    demoMode,
  });

  const escalationLimitSec = demoMode ? 20 : 180;

  const navItems: { id: ActiveTab; label: string; icon: typeof LayoutDashboard }[] = [
    { id: "overview", label: "Overview", icon: LayoutDashboard },
    { id: "metrics", label: "Telemetry", icon: Activity },
    { id: "control", label: "Haptic Actuator", icon: Sliders },
    { id: "recovery", label: "Recovery Delta", icon: History },
    { id: "alerts", label: "Alert Escalation", icon: AlertTriangle },
  ];

  return (
    <div className="min-h-screen bg-[#F0F5FA] text-[#0F172A] flex flex-col font-sans selection:bg-[#93C5FD]">
      {/* Top Bar mimicking the light-blue header banner in reference */}
      <header className="sticky top-0 z-40 bg-[#93C5FD] border-b border-[#7DD3FC] px-4 py-2.5 shadow-sm">
        <div className="mx-auto flex max-w-7xl items-center justify-between">
          <div className="flex items-center gap-3">
            {/* Traffic-light / window control dots matching top-left of reference */}
            <div className="flex items-center gap-1.5 pr-2">
              <span className="h-2.5 w-2.5 rounded-full bg-[#EF4444]" />
              <span className="h-2.5 w-2.5 rounded-full bg-[#F59E0B]" />
              <span className="h-2.5 w-2.5 rounded-full bg-[#10B981]" />
            </div>

            <div className="h-4 w-[1px] bg-sky-300" />

            <div className="flex items-center gap-2">
              <span className="font-bold tracking-tight text-[#0F172A] text-sm sm:text-base">
                ASHA
              </span>
              <span className="rounded bg-white/70 px-2 py-0.5 text-[11px] font-semibold text-[#0369A1]">
                {deviceId}
              </span>
            </div>
          </div>

          {/* Quick status on top right */}
          <div className="flex items-center gap-3">
            <span
              className={`inline-flex items-center gap-1.5 rounded-full px-2.5 py-0.5 text-xs font-semibold ${
                isDeviceOnline
                  ? "bg-emerald-100 text-emerald-800"
                  : "bg-rose-100 text-rose-800"
              }`}
            >
              <span
                className={`h-2 w-2 rounded-full ${
                  isDeviceOnline ? "bg-emerald-500 animate-pulse" : "bg-rose-500"
                }`}
              />
              {isDeviceOnline ? "Online" : "Offline (>5s)"}
            </span>

            {/* Mobile menu trigger */}
            <button
              type="button"
              onClick={() => setMobileMenuOpen(!mobileMenuOpen)}
              className="lg:hidden p-1.5 rounded bg-white/60 text-[#0F172A] hover:bg-white"
              aria-label="Toggle menu"
            >
              {mobileMenuOpen ? <X className="h-5 w-5" /> : <Menu className="h-5 w-5" />}
            </button>
          </div>
        </div>
      </header>

      {/* Main Container with Sidebar + Content Area */}
      <div className="mx-auto flex w-full max-w-7xl flex-1 px-3 py-4 sm:px-6 sm:py-6 lg:gap-6">
        {/* Left Vertical Navigation Bar (Matching the Blue Sidebar with horizontal stripes in reference) */}
        <aside
          className={`fixed inset-y-0 left-0 z-30 w-56 transform bg-[#93C5FD] p-4 transition-transform duration-200 ease-in-out lg:static lg:block lg:w-48 lg:rounded-2xl lg:shadow-sm ${
            mobileMenuOpen ? "translate-x-0" : "-translate-x-full lg:translate-x-0"
          }`}
        >
          <div className="flex flex-col h-full justify-between pt-14 lg:pt-0">
            {/* Nav Slots styled with crisp white accent lines like reference sidebar */}
            <nav className="flex flex-col gap-2" aria-label="Main Navigation">
              {navItems.map((item) => {
                const Icon = item.icon;
                const active = activeTab === item.id;
                return (
                  <button
                    key={item.id}
                    onClick={() => {
                      setActiveTab(item.id);
                      setMobileMenuOpen(false);
                    }}
                    className={`flex items-center gap-3 rounded-xl px-3 py-2.5 text-xs font-semibold transition-all ${
                      active
                        ? "bg-white text-[#0284C7] shadow-sm font-bold"
                        : "text-[#0F172A] hover:bg-white/40"
                    }`}
                  >
                    <Icon className="h-4 w-4 shrink-0" />
                    <span>{item.label}</span>
                  </button>
                );
              })}
            </nav>

            {/* Sidebar bottom indicator */}
            <div className="rounded-xl bg-white/40 p-3 text-[11px] text-[#0369A1]">
              <div className="font-semibold text-[#0F172A]">Broker EMQX</div>
              <div className="truncate font-mono text-[10px] opacity-80">{brokerStatus}</div>
            </div>
          </div>
        </aside>

        {/* Content Display Area */}
        <main className="flex-1 min-w-0 flex flex-col gap-5">
          {/* Status Sub-header for Device ID switcher and mode */}
          <StatusHeader
            brokerUrl={BROKER_URL}
            prefix={TOPIC_PREFIX}
            deviceId={deviceId}
            onDeviceIdChange={setDeviceId}
            brokerStatus={brokerStatus}
            isDeviceOnline={isDeviceOnline}
            demoMode={demoMode}
            onDemoModeChange={setDemoMode}
          />

          {/* TAB 1: OVERVIEW (The 4-Card Hero Grid from the reference image) */}
          {activeTab === "overview" && (
            <div className="flex flex-col gap-5">
              {/* Reference 4-Card Hero Grid */}
              <div className="grid grid-cols-1 gap-5 md:grid-cols-2 lg:grid-cols-12">
                {/* 1. Top-Left: Radial Semicircle Gauge (4 cols) */}
                <div className="lg:col-span-4 min-h-[310px]">
                  <RadialGaugeCard latest={latest} isDeviceOnline={isDeviceOnline} />
                </div>

                {/* 2. Top-Right: Smooth Dual-Line Chart (8 cols) */}
                <div className="lg:col-span-8 min-h-[310px]">
                  <DualLineChartCard history={history} latest={latest} />
                </div>

                {/* 3. Bottom-Left: Grouped 01-06 Bar Chart (8 cols) */}
                <div className="lg:col-span-8 min-h-[310px]">
                  <GroupedBarChartCard sessions={sessions} />
                </div>

                {/* 4. Bottom-Right: Donut Ring Chart (4 cols) */}
                <div className="lg:col-span-4 min-h-[310px]">
                  <DonutChartCard
                    history={history}
                    currentLevel={latest?.stress_level}
                  />
                </div>
              </div>

              {/* Live Metric Row for immediate sensor values */}
              <LiveMetricsCards latest={latest} isDeviceOnline={isDeviceOnline} />

              {/* Quick Actions Row */}
              <div className="grid grid-cols-1 gap-5 lg:grid-cols-12">
                <div className="lg:col-span-7">
                  <ControlPanel
                    disabled={!isDeviceOnline}
                    lastCommandAt={lastCommandAt}
                    onSendCommand={sendCommand}
                  />
                </div>
                <div className="lg:col-span-5">
                  <EscalationBanner
                    highStressSec={highStressSec}
                    escalationLimitSec={escalationLimitSec}
                    lastAlert={lastAlert}
                    onSendTestAlert={sendTestAlert}
                  />
                </div>
              </div>
            </div>
          )}

          {/* TAB 2: TELEMETRY DETAIL */}
          {activeTab === "metrics" && (
            <div className="flex flex-col gap-5">
              <LiveMetricsCards latest={latest} isDeviceOnline={isDeviceOnline} />
              <div className="grid grid-cols-1 gap-5 lg:grid-cols-12">
                <div className="lg:col-span-6">
                  <RadialGaugeCard latest={latest} isDeviceOnline={isDeviceOnline} />
                </div>
                <div className="lg:col-span-6">
                  <DonutChartCard history={history} currentLevel={latest?.stress_level} />
                </div>
              </div>
              <DualLineChartCard history={history} latest={latest} />
            </div>
          )}

          {/* TAB 3: HAPTIC CONTROL */}
          {activeTab === "control" && (
            <div className="flex flex-col gap-5">
              <ControlPanel
                isDeviceOnline={isDeviceOnline}
                onSendCommand={sendCommand}
              />
              <LiveMetricsCards latest={latest} isDeviceOnline={isDeviceOnline} />
            </div>
          )}

          {/* TAB 4: RECOVERY DELTA & SESSIONS */}
          {activeTab === "recovery" && (
            <div className="flex flex-col gap-5">
              <GroupedBarChartCard sessions={sessions} />
              <RecoveryAnalytics sessions={sessions} />
            </div>
          )}

          {/* TAB 5: ALERTS & ESCALATION */}
          {activeTab === "alerts" && (
            <div className="flex flex-col gap-5">
              <EscalationBanner
                highStressSec={highStressSec}
                escalationLimitSec={escalationLimitSec}
                lastAlert={lastAlert}
                onSendTestAlert={sendTestAlert}
              />
              <LiveMetricsCards latest={latest} isDeviceOnline={isDeviceOnline} />
            </div>
          )}
        </main>
      </div>
    </div>
  );
}
