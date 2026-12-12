"use client";

import type { StressLevel, TelemetryPayload } from "@/types/asha";
import { CardHeader } from "@/components/CardHeader";

interface RadialGaugeCardProps {
  latest: TelemetryPayload | null;
  isDeviceOnline: boolean;
}

const MIN_BPM = 40;
const MAX_BPM = 160;
const CX = 130;
const CY = 128;
const R = 96;

const STATE_LABEL: Record<StressLevel, { text: string; className: string }> = {
  CALIBRATING: { text: "Kalibrasi", className: "bg-[#FEF3C7] text-[#92400E]" },
  CALM: { text: "Tenang", className: "bg-[#DCFCE7] text-[#166534]" },
  ACTIVE_EXERCISE: { text: "Bergerak", className: "bg-[#F1F5F9] text-[#334155]" },
  ELEVATED: { text: "Mulai tegang", className: "bg-[#FEF3C7] text-[#92400E]" },
  HIGH_STRESS: { text: "Stres tinggi", className: "bg-[#FFE4E6] text-[#9F1239]" },
  HAPTIC_BREATHING: { text: "Napas haptik", className: "bg-[#E0F2FE] text-[#075985]" },
};

const toT = (bpm: number) => (Math.max(MIN_BPM, Math.min(MAX_BPM, bpm)) - MIN_BPM) / (MAX_BPM - MIN_BPM);

function point(t: number, radius = R) {
  const a = Math.PI * (1 - t);
  return { x: CX + radius * Math.cos(a), y: CY - radius * Math.sin(a) };
}

function arc(t1: number, t2: number) {
  const a = point(t1);
  const b = point(t2);
  return `M ${a.x.toFixed(2)} ${a.y.toFixed(2)} A ${R} ${R} 0 0 1 ${b.x.toFixed(2)} ${b.y.toFixed(2)}`;
}

export function RadialGaugeCard({ latest, isDeviceOnline }: RadialGaugeCardProps) {
  const live = latest !== null && isDeviceOnline;
  const threshold = latest?.personal_threshold_bpm ?? null;

  // Zones follow this wearer's own threshold, not a population norm:
  // green up to 10 bpm under the limit, amber up to the limit, red above it.
  const zones =
    threshold !== null
      ? [
          { from: 0, to: toT(threshold - 10), color: "#22C55E" },
          { from: toT(threshold - 10), to: toT(threshold), color: "#F59E0B" },
          { from: toT(threshold), to: 1, color: "#F43F5E" },
        ].filter((z) => z.to > z.from)
      : [];

  const needleT = live ? toT(latest.bpm) : 0;
  const tip = point(needleT, R - 24);
  const state = live ? STATE_LABEL[latest.stress_level] : null;

  return (
    <section aria-label="Detak jantung" className="asha-card flex h-full flex-col p-5">
      <CardHeader
        title="Detak jantung"
        description="Sensor PPG vs ambang personal"
        aside={
          <span
            className={`rounded-md px-2 py-0.5 text-xs font-semibold ${
              state ? state.className : "bg-[#F1F5F9] text-[#475569]"
            }`}
          >
            {state ? state.text : isDeviceOnline ? "Menunggu" : "Offline"}
          </span>
        }
      />

      <div className="flex flex-1 items-center justify-center py-3">
        <svg
          viewBox="0 0 260 168"
          className="h-auto w-full max-w-[280px]"
          role="img"
          aria-label={
            live
              ? `${latest.bpm.toFixed(1)} bpm, ambang ${threshold?.toFixed(1)} bpm`
              : "Belum ada data detak jantung"
          }
        >
          {/* Scale ticks every 10 bpm, labelled every 40 */}
          {Array.from({ length: 13 }, (_, i) => {
            const t = i / 12;
            const outer = point(t, R + 16);
            const inner = point(t, R + (i % 4 === 0 ? 10 : 12));
            return (
              <line
                key={i}
                x1={inner.x}
                y1={inner.y}
                x2={outer.x}
                y2={outer.y}
                stroke="#94A3B8"
                strokeWidth={i % 4 === 0 ? 1.5 : 1}
              />
            );
          })}
          {[40, 80, 120, 160].map((v) => {
            const p = point(toT(v), R + 26);
            return (
              <text
                key={v}
                x={p.x}
                y={p.y + 3}
                textAnchor="middle"
                className="font-mono-num fill-[#64748B] text-[9px]"
              >
                {v}
              </text>
            );
          })}

          <path d={arc(0, 1)} fill="none" stroke="#E2E8F0" strokeWidth={16} />
          {zones.map((z) => (
            <path key={z.color} d={arc(z.from, z.to)} fill="none" stroke={z.color} strokeWidth={16} />
          ))}

          {threshold !== null && (
            <line
              x1={point(toT(threshold), R - 11).x}
              y1={point(toT(threshold), R - 11).y}
              x2={point(toT(threshold), R + 11).x}
              y2={point(toT(threshold), R + 11).y}
              stroke="#0F172A"
              strokeWidth={2.5}
            />
          )}

          {live && (
            <g>
              <line x1={CX} y1={CY} x2={tip.x} y2={tip.y} stroke="#0F172A" strokeWidth={3} strokeLinecap="round" />
              <circle cx={CX} cy={CY} r={6} fill="#0F172A" />
              <circle cx={CX} cy={CY} r={2.5} fill="#FFFFFF" />
            </g>
          )}

          <rect x={CX - 42} y={CY + 12} width={84} height={26} rx={5} fill="#FFFFFF" stroke="#CBD5E1" />
          <text
            x={CX}
            y={CY + 30}
            textAnchor="middle"
            className="font-mono-num fill-[#0F172A] text-[15px] font-semibold"
          >
            {live ? latest.bpm.toFixed(1) : "--"}
          </text>
        </svg>
      </div>

      <dl className="grid grid-cols-2 gap-2 border-t border-[var(--line)] pt-3 text-xs">
        <div className="rounded-lg bg-[var(--well)] p-2.5">
          <dt className="text-[var(--ink-3)]">Ambang personal</dt>
          <dd className="font-mono-num mt-0.5 font-semibold text-[var(--ink)]">
            {threshold !== null ? `${threshold.toFixed(1)} bpm` : "--"}
          </dd>
        </div>
        <div className="rounded-lg bg-[var(--well)] p-2.5">
          <dt className="text-[var(--ink-3)]">Selisih dari ambang</dt>
          <dd
            className={`font-mono-num mt-0.5 font-semibold ${
              !live || threshold === null
                ? "text-[var(--ink)]"
                : latest.bpm >= threshold
                  ? "text-[var(--bpm-text)]"
                  : "text-[#15803D]"
            }`}
          >
            {live && threshold !== null
              ? `${latest.bpm - threshold >= 0 ? "+" : ""}${(latest.bpm - threshold).toFixed(1)} bpm`
              : "--"}
          </dd>
        </div>
      </dl>
    </section>
  );
}
