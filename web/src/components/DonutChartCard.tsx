"use client";

import { Cell, Pie, PieChart, ResponsiveContainer } from "recharts";
import type { StressLevel, TelemetryPoint } from "@/types/asha";
import { CardHeader } from "@/components/CardHeader";

interface DonutChartCardProps {
  history: TelemetryPoint[];
}

const GROUPS: {
  key: string;
  label: string;
  color: string;
  levels: StressLevel[];
}[] = [
  { key: "calm", label: "Tenang", color: "#16A34A", levels: ["CALM"] },
  {
    key: "tense",
    label: "Tegang",
    color: "#F43F5E",
    levels: ["ELEVATED", "HIGH_STRESS"],
  },
  {
    key: "breathing",
    label: "Napas haptik",
    color: "#0369A1",
    levels: ["HAPTIC_BREATHING"],
  },
  {
    key: "moving",
    label: "Bergerak",
    color: "#64748B",
    levels: ["ACTIVE_EXERCISE"],
  },
  {
    key: "calibrating",
    label: "Kalibrasi",
    color: "#A16207",
    levels: ["CALIBRATING"],
  },
];

export function DonutChartCard({ history }: DonutChartCardProps) {
  const total = history.length;
  const rows = GROUPS.map((g) => {
    const count = history.filter((p) =>
      g.levels.includes(p.stress_level),
    ).length;
    return {
      ...g,
      count,
      pct: total > 0 ? Math.round((count / total) * 100) : 0,
    };
  });
  const calm = rows[0];

  return (
    <section
      aria-label="Sebaran status"
      className="asha-card flex h-full flex-col p-5"
    >
      <CardHeader
        title="Sebaran status"
        description={
          total > 0 ? `Dari ${total} paket terakhir` : "Belum ada data masuk"
        }
      />

      <div className="relative mx-auto my-3 h-40 w-40">
        <ResponsiveContainer width="100%" height="100%">
          <PieChart>
            <Pie
              data={
                total > 0
                  ? rows.filter((r) => r.count > 0)
                  : [{ key: "empty", count: 1, color: "#E2E8F0" }]
              }
              dataKey="count"
              nameKey="key"
              innerRadius={50}
              outerRadius={72}
              paddingAngle={total > 0 ? 3 : 0}
              strokeWidth={0}
              isAnimationActive={false}
            >
              {(total > 0
                ? rows.filter((r) => r.count > 0)
                : [{ key: "empty", color: "#E2E8F0" }]
              ).map((r) => (
                <Cell key={r.key} fill={r.color} />
              ))}
            </Pie>
          </PieChart>
        </ResponsiveContainer>
        <div className="pointer-events-none absolute inset-0 flex flex-col items-center justify-center">
          <span className="font-mono-num text-xl font-semibold text-[var(--ink)]">
            {total > 0 ? `${calm.pct}%` : "--"}
          </span>
          <span className="text-[11px] text-[var(--ink-3)]">tenang</span>
        </div>
      </div>

      <dl className="mt-auto divide-y divide-[var(--line)] border-t border-[var(--line)] text-xs">
        {rows.map((r) => (
          <div key={r.key} className="flex items-center justify-between py-1.5">
            <dt className="flex items-center gap-2 text-[var(--ink-2)]">
              <span
                aria-hidden="true"
                className="h-2.5 w-2.5 rounded-sm"
                style={{ backgroundColor: r.color }}
              />
              {r.label}
            </dt>
            <dd className="font-mono-num text-[var(--ink)]">
              {total > 0 ? `${r.pct}%` : "--"}
            </dd>
          </div>
        ))}
      </dl>
    </section>
  );
}
