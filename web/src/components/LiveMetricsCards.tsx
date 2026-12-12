"use client";

import type { StressLevel, TelemetryPayload } from "@/types/asha";

interface LiveMetricsCardsProps {
  latest: TelemetryPayload | null;
  isDeviceOnline: boolean;
}

const STATE_INFO: Record<
  StressLevel,
  { label: string; dot: string; text: string; note: string }
> = {
  CALM: {
    label: "CALM",
    dot: "bg-[#15803D]",
    text: "text-[#15803D]",
    note: "Dalam rentang baseline normal.",
  },
  ACTIVE_EXERCISE: {
    label: "ACTIVE EXERCISE",
    dot: "bg-[#475569]",
    text: "text-[#475569]",
    note: "Gerakan terdeteksi, haptik ditahan.",
  },
  ELEVATED: {
    label: "ELEVATED",
    dot: "bg-[#B45309]",
    text: "text-[#B45309]",
    note: "Mulai tegang saat diam.",
  },
  HIGH_STRESS: {
    label: "HIGH STRESS",
    dot: "bg-[#C81E1E]",
    text: "text-[#C81E1E]",
    note: "Melewati batas personal saat diam.",
  },
  HAPTIC_BREATHING: {
    label: "HAPTIC BREATHING",
    dot: "bg-[#0369A1]",
    text: "text-[#0369A1]",
    note: "Panduan napas taktil aktif.",
  },
  CALIBRATING: {
    label: "CALIBRATING",
    dot: "bg-[#0F172A]",
    text: "text-[#0F172A]",
    note: "Merekam baseline rileks 30 detik.",
  },
};

function pct(val: number, min: number, max: number): number {
  return Math.max(0, Math.min(100, ((val - min) / (max - min)) * 100));
}

export function LiveMetricsCards({ latest, isDeviceOnline }: LiveMetricsCardsProps) {
  const stateMeta =
    latest && isDeviceOnline ? STATE_INFO[latest.stress_level] ?? STATE_INFO.CALM : null;
  const bpmDiff = latest ? latest.bpm - latest.personal_threshold_bpm : null;
  const rmssdDiff = latest ? latest.rmssd - latest.personal_threshold_rmssd : null;
  const isMoving = latest?.motion_state === "MOVING";

  return (
    <section
      aria-label="Pembacaan Biometrik Real-time"
      className="asha-card"
    >
      <div className="grid grid-cols-1 divide-y divide-[#E2E8F0] sm:grid-cols-2 sm:divide-y-0 lg:grid-cols-4 lg:divide-x">
        {/* Col 1: State & Haptic Phase */}
        <div className="flex flex-col justify-between p-4 sm:border-b sm:border-r sm:border-[#E2E8F0] lg:border-b-0 lg:border-r-0 sm:p-5">
          <div className="flex items-center justify-between text-[11px] font-medium uppercase tracking-wider text-[#475569]">
            <span>State</span>
            <span className="font-mono-num">
              {latest?.haptic_active && isDeviceOnline ? "PWM ON" : "PWM OFF"}
            </span>
          </div>

          <div className="mt-3">
            {stateMeta ? (
              <>
                <div className="flex items-center gap-2">
                  <span aria-hidden="true" className={`h-2.5 w-2.5 rounded-full ${stateMeta.dot}`} />
                  <span className={`text-lg font-bold tracking-tight ${stateMeta.text}`}>
                    {stateMeta.label}
                  </span>
                </div>
                <p className="mt-1.5 text-xs text-[#475569]">{stateMeta.note}</p>
              </>
            ) : (
              <>
                <div className="text-lg font-semibold text-[#64748B]">STANDBY</div>
                <p className="mt-1.5 text-xs text-[#475569]">
                  Menunggu paket telemetry dari perangkat.
                </p>
              </>
            )}
          </div>

          <div className="mt-4 border-t border-[#E2E8F0] pt-2.5 flex items-center justify-between text-xs">
            <span className="text-[#475569]">Breath Pacer</span>
            <span
              className={`font-mono-num font-semibold ${
                latest?.haptic_active && isDeviceOnline ? "text-[#0369A1]" : "text-[#64748B]"
              }`}
            >
              {latest?.haptic_active && isDeviceOnline ? latest.breath_phase : "IDLE"}
            </span>
          </div>
        </div>

        {/* Col 2: Heart Rate (BPM) */}
        <div className="flex flex-col justify-between p-4 sm:border-b sm:border-[#E2E8F0] lg:border-b-0 sm:p-5">
          <div className="flex items-center justify-between text-[11px] font-medium uppercase tracking-wider text-[#475569]">
            <span>Heart Rate</span>
            <span className="font-mono-num">PPG</span>
          </div>

          <div className="mt-2 flex items-baseline gap-1.5">
            <span className="font-mono-num text-4xl font-semibold tracking-tight text-[#0F172A]">
              {latest ? latest.bpm.toFixed(1) : "--"}
            </span>
            <span className="text-xs text-[#475569]">bpm</span>
          </div>

          <div className="mt-4">
            <div className="relative h-1.5 w-full bg-[#E2E8F0]">
              {latest && (
                <>
                  <div
                    className={`h-full transition-all duration-200 ${
                      bpmDiff !== null && bpmDiff >= 0 ? "bg-[#C81E1E]" : "bg-[#0F172A]"
                    }`}
                    style={{ width: `${pct(latest.bpm, 50, 140)}%` }}
                  />
                  <div
                    aria-hidden="true"
                    title={`Personal Threshold: ${latest.personal_threshold_bpm.toFixed(1)} bpm`}
                    className="absolute -top-1 h-3.5 w-0.5 bg-[#C81E1E]"
                    style={{ left: `${pct(latest.personal_threshold_bpm, 50, 140)}%` }}
                  />
                </>
              )}
            </div>
            <div className="mt-2 flex items-center justify-between text-[11px]">
              <span className="font-mono-num text-[#475569]">
                Limit {latest ? `${latest.personal_threshold_bpm.toFixed(1)}` : "--"}
              </span>
              <span
                className={`font-mono-num font-medium ${
                  bpmDiff === null
                    ? "text-[#64748B]"
                    : bpmDiff >= 0
                      ? "text-[#C81E1E]"
                      : "text-[#15803D]"
                }`}
              >
                {bpmDiff === null ? "--" : `${bpmDiff >= 0 ? "+" : ""}${bpmDiff.toFixed(1)}`}
              </span>
            </div>
          </div>
        </div>

        {/* Col 3: HRV (RMSSD) */}
        <div className="flex flex-col justify-between p-4 sm:border-r sm:border-[#E2E8F0] lg:border-r-0 sm:p-5">
          <div className="flex items-center justify-between text-[11px] font-medium uppercase tracking-wider text-[#475569]">
            <span>HRV (RMSSD)</span>
            <span className="font-mono-num">ms</span>
          </div>

          <div className="mt-2 flex items-baseline gap-1.5">
            <span className="font-mono-num text-4xl font-semibold tracking-tight text-[#0F172A]">
              {latest ? latest.rmssd.toFixed(1) : "--"}
            </span>
            <span className="text-xs text-[#475569]">ms</span>
          </div>

          <div className="mt-4">
            <div className="relative h-1.5 w-full bg-[#E2E8F0]">
              {latest && (
                <>
                  <div
                    className={`h-full transition-all duration-200 ${
                      rmssdDiff !== null && rmssdDiff <= 0 ? "bg-[#B45309]" : "bg-[#0E7490]"
                    }`}
                    style={{ width: `${pct(latest.rmssd, 0, 80)}%` }}
                  />
                  <div
                    aria-hidden="true"
                    title={`Personal Threshold: ${latest.personal_threshold_rmssd.toFixed(1)} ms`}
                    className="absolute -top-1 h-3.5 w-0.5 bg-[#0F172A]"
                    style={{ left: `${pct(latest.personal_threshold_rmssd, 0, 80)}%` }}
                  />
                </>
              )}
            </div>
            <div className="mt-2 flex items-center justify-between text-[11px]">
              <span className="font-mono-num text-[#475569]">
                Min {latest ? `${latest.personal_threshold_rmssd.toFixed(1)} ms` : "--"}
              </span>
              <span
                className={`font-mono-num font-medium ${
                  rmssdDiff === null
                    ? "text-[#64748B]"
                    : rmssdDiff <= 0
                      ? "text-[#C81E1E]"
                      : "text-[#15803D]"
                }`}
              >
                {rmssdDiff === null ? "--" : `${rmssdDiff >= 0 ? "+" : ""}${rmssdDiff.toFixed(1)}`}
              </span>
            </div>
          </div>
        </div>

        {/* Col 4: Motion Gating (MPU6050) */}
        <div className="flex flex-col justify-between p-4 sm:p-5">
          <div className="flex items-center justify-between text-[11px] font-medium uppercase tracking-wider text-[#475569]">
            <span>Motion Gating</span>
            <span className="font-mono-num">MPU6050</span>
          </div>

          <div className="mt-2 flex items-baseline justify-between gap-2">
            <div className="flex items-baseline gap-1.5">
              <span className="font-mono-num text-4xl font-semibold tracking-tight text-[#0F172A]">
                {latest ? latest.accel_mag.toFixed(2) : "--"}
              </span>
              <span className="text-xs text-[#475569]">g</span>
            </div>
            <span
              className={`font-mono-num text-xs font-semibold ${
                !latest
                  ? "text-[#64748B]"
                  : isMoving
                    ? "text-[#0369A1]"
                    : "text-[#15803D]"
              }`}
            >
              {latest ? latest.motion_state : "--"}
            </span>
          </div>

          <div className="mt-4">
            <div className="relative h-1.5 w-full bg-[#E2E8F0]">
              {latest && (
                <>
                  <div
                    className={`h-full transition-all duration-200 ${
                      isMoving ? "bg-[#0369A1]" : "bg-[#475569]"
                    }`}
                    style={{ width: `${pct(latest.accel_mag, 0, 1)}%` }}
                  />
                  <div
                    aria-hidden="true"
                    title="Motion Gate: 0.25g"
                    className="absolute -top-1 h-3.5 w-0.5 bg-[#0369A1]"
                    style={{ left: "25%" }}
                  />
                </>
              )}
            </div>
            <div className="mt-2 flex items-center justify-between text-[11px] text-[#475569]">
              <span className="font-mono-num">Gate 0.25g</span>
              <span>{isMoving ? "Haptik ditahan" : "Posisi diam"}</span>
            </div>
          </div>
        </div>
      </div>
    </section>
  );
}
