"use client";

import {
  Bar,
  BarChart,
  CartesianGrid,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from "recharts";
import type { StoredSession } from "@/types/asha";
import { CardHeader, EmptyNote } from "@/components/CardHeader";

interface GroupedBarChartCardProps {
  sessions: StoredSession[];
}

const MAX_SESSIONS = 6;

export function GroupedBarChartCard({ sessions }: GroupedBarChartCardProps) {
  // sessions arrive newest first; the chart reads left to right in time order.
  const recent = sessions.slice(0, MAX_SESSIONS).reverse();
  const data = recent.map((s) => ({
    name: s.session_id,
    before: Number(s.bpm_before.toFixed(1)),
    after: Number(s.bpm_after.toFixed(1)),
  }));
  const meanDelta =
    recent.length > 0 ? recent.reduce((acc, s) => acc + s.recovery_delta_bpm, 0) / recent.length : null;

  return (
    <section aria-label="Sesi napas haptik" className="asha-card flex h-full flex-col p-5">
      <CardHeader
        title="Apakah sesi napas menurunkan BPM?"
        description={`BPM sebelum dan sesudah, ${MAX_SESSIONS} sesi terakhir`}
        aside={
          <div className="flex flex-wrap items-center gap-x-4 gap-y-1 text-xs text-[var(--ink-2)]">
            <span className="flex items-center gap-1.5">
              <span aria-hidden="true" className="h-2.5 w-2.5 rounded-sm bg-[#94A3B8]" />
              Sebelum
            </span>
            <span className="flex items-center gap-1.5">
              <span aria-hidden="true" className="h-2.5 w-2.5 rounded-sm bg-[var(--bpm)]" />
              Sesudah
            </span>
            {meanDelta !== null && (
              <span className="font-mono-num font-semibold text-[var(--ink)]">
                rata-rata {meanDelta > 0 ? "+" : ""}
                {meanDelta.toFixed(1)} bpm
              </span>
            )}
          </div>
        }
      />

      <div className="mt-3 h-60 w-full flex-1">
        {data.length === 0 ? (
          <EmptyNote
            title="Belum ada sesi napas"
            hint="Sesi tercatat otomatis setelah panduan napas haptik selesai, baik dipicu stres maupun lewat Kontrol haptik."
          />
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={data} margin={{ top: 8, right: 4, left: -12, bottom: 0 }} barGap={3}>
              <CartesianGrid stroke="#E2E8F0" vertical={false} />
              <XAxis
                dataKey="name"
                tick={{ fill: "#475569", fontSize: 11 }}
                axisLine={{ stroke: "#CBD5E1" }}
                tickLine={false}
              />
              <YAxis
                domain={[40, "auto"]}
                tick={{ fill: "#64748B", fontSize: 10 }}
                axisLine={false}
                tickLine={false}
                width={40}
              />
              <Tooltip
                cursor={{ fill: "#F1F5F9" }}
                contentStyle={{
                  backgroundColor: "#FFFFFF",
                  borderColor: "#CBD5E1",
                  borderRadius: 8,
                  fontSize: 12,
                  color: "#0F172A",
                }}
              />
              <Bar dataKey="before" name="Sebelum (bpm)" fill="#94A3B8" radius={[3, 3, 0, 0]} maxBarSize={22} isAnimationActive={false} />
              <Bar dataKey="after" name="Sesudah (bpm)" fill="#F43F5E" radius={[3, 3, 0, 0]} maxBarSize={22} isAnimationActive={false} />
            </BarChart>
          </ResponsiveContainer>
        )}
      </div>
    </section>
  );
}
