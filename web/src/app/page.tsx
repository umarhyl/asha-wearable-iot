"use client";

import { ControlPanel } from "@/components/ControlPanel";
import { EscalationBanner } from "@/components/EscalationBanner";
import { LiveMetricsCards } from "@/components/LiveMetricsCards";
import { RecoveryAnalytics } from "@/components/RecoveryAnalytics";
import { StatusHeader } from "@/components/StatusHeader";
import { TelemetryCharts } from "@/components/TelemetryCharts";
import { useAshaMqtt } from "@/hooks/useAshaMqtt";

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

  return (
    <div className="min-h-screen">
      <StatusHeader
        brokerUrl={brokerUrl}
        prefix={prefix}
        deviceId={deviceId}
        onDeviceIdChange={setDeviceId}
        brokerStatus={brokerStatus}
        isDeviceOnline={isDeviceOnline}
        demoMode={demoMode}
        onDemoModeChange={setDemoMode}
      />

      <main className="mx-auto flex max-w-6xl flex-col gap-4 px-4 py-5 sm:px-6 lg:px-8">
        <LiveMetricsCards latest={latest} isDeviceOnline={isDeviceOnline} />

        <TelemetryCharts history={history} latest={latest} />

        <div className="grid grid-cols-1 gap-4 lg:grid-cols-12">
          <div className="lg:col-span-7">
            <ControlPanel
              disabled={brokerStatus !== "connected"}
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

        <RecoveryAnalytics sessions={sessions} />

        <footer className="border-t border-[#E4E4DE] py-4 text-center text-[11px] text-[#76766F]">
          ASHA (Adaptive Stress &amp; Haptic Assistant) &middot; Personal wellness IoT prototype, not
          a clinical diagnostic device.
        </footer>
      </main>
    </div>
  );
}
