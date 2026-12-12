"use client";

import {
  CartesianGrid,
  Line,
  LineChart,
  ReferenceLine,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from "recharts";
import type { TelemetryPayload, TelemetryPoint } from "@/types/asha";
import { CardHeader, EmptyNote } from "@/components/CardHeader";

interface DualLineChartCardProps {
  history: TelemetryPoint[];
  latest: TelemetryPayload | null;
}

const WINDOW = 30;

export function DualLineChartCard({ history, latest }: DualLineChartCardProps) {
  const data = history.slice(-WINDOW);

  return (
    <section aria-label="BPM dan HRV" className="asha-card flex h-full flex-col p-5">
      <CardHeader
        title="BPM dan HRV bergerak berlawanan?"
        description={`${WINDOW} paket terakhir. Saat stres, BPM naik dan RMSSD turun.`}
        aside={
          <ul className="flex flex-wrap gap-x-4 gap-y-1 text-xs">
            <li className="flex items-center gap-1.5 text-[var(--ink-2)]">
              <span aria-hidden="true" className="h-0.5 w-4 bg-[var(--bpm)]" />
              BPM{" "}
              <span className="font-mono-num font-semibold text-[var(--bpm-text)]">
                {latest ? latest.bpm.toFixed(1) : "--"}
              </span>
            </li>
            <li className="flex items-center gap-1.5 text-[var(--ink-2)]">
              <span aria-hidden="true" className="h-0.5 w-4 bg-[var(--hrv)]" />
              RMSSD{" "}
              <span className="font-mono-num font-semibold text-[var(--hrv-text)]">
                {latest ? `${latest.rmssd.toFixed(1)} ms` : "--"}
              </span>
            </li>
          </ul>
        }
      />

      <div className="mt-3 h-60 w-full flex-1">
        {data.length === 0 ? (
          <EmptyNote
            title="Belum ada telemetri"
            hint="Garis muncul begitu gelang mengirim paket ke topik telemetry. Cek Device ID di atas jika lama kosong."
          />
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <LineChart data={data} margin={{ top: 8, right: 4, left: -12, bottom: 0 }}>
              <CartesianGrid stroke="#E2E8F0" vertical horizontal={false} />
              <XAxis
                dataKey="timeLabel"
                tick={{ fill: "#64748B", fontSize: 10 }}
                axisLine={{ stroke: "#CBD5E1" }}
                tickLine={false}
                minTickGap={36}
              />
              <YAxis
                yAxisId="bpm"
                domain={[40, 160]}
                tick={{ fill: "#BE123C", fontSize: 10 }}
                axisLine={false}
                tickLine={false}
                width={40}
              />
              <YAxis
                yAxisId="hrv"
                orientation="right"
                domain={[0, 100]}
                tick={{ fill: "#0E7490", fontSize: 10 }}
                axisLine={false}
                tickLine={false}
                width={32}
              />
              <Tooltip
                contentStyle={{
                  backgroundColor: "#FFFFFF",
                  borderColor: "#CBD5E1",
                  borderRadius: 8,
                  fontSize: 12,
                  color: "#0F172A",
                }}
              />
              {latest && (
                <ReferenceLine
                  yAxisId="bpm"
                  y={latest.personal_threshold_bpm}
                  stroke="#BE123C"
                  strokeDasharray="4 4"
                  label={{
                    value: `Ambang ${latest.personal_threshold_bpm.toFixed(0)}`,
                    position: "insideTopLeft",
                    fill: "#BE123C",
                    fontSize: 10,
                  }}
                />
              )}
              <Line
                yAxisId="bpm"
                type="monotone"
                dataKey="bpm"
                name="BPM"
                stroke="#F43F5E"
                strokeWidth={2}
                dot={{ r: 2, fill: "#F43F5E", strokeWidth: 0 }}
                isAnimationActive={false}
              />
              <Line
                yAxisId="hrv"
                type="monotone"
                dataKey="rmssd"
                name="RMSSD (ms)"
                stroke="#0891B2"
                strokeWidth={2}
                dot={{ r: 2, fill: "#0891B2", strokeWidth: 0 }}
                isAnimationActive={false}
              />
            </LineChart>
          </ResponsiveContainer>
        )}
      </div>
    </section>
  );
}
