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

interface TelemetryChartsProps {
  history: TelemetryPoint[];
  latest: TelemetryPayload | null;
}

function stats(nums: number[]): { min: number; avg: number; max: number } | null {
  if (nums.length === 0) return null;
  let min = nums[0];
  let max = nums[0];
  let sum = 0;
  for (const n of nums) {
    if (n < min) min = n;
    if (n > max) max = n;
    sum += n;
  }
  return { min, avg: sum / nums.length, max };
}

export function TelemetryCharts({ history, latest }: TelemetryChartsProps) {
  const bpmLimit = latest?.personal_threshold_bpm;
  const rmssdLimit = latest?.personal_threshold_rmssd;
  const bpmStats = stats(history.map((p) => p.bpm));
  const rmssdStats = stats(history.map((p) => p.rmssd));

  return (
    <section aria-label="Grafik Telemetri Langsung" className="grid grid-cols-1 gap-4 lg:grid-cols-2">
      {/* BPM Plotter */}
      <div className="asha-card rounded-xl p-4 sm:p-5">
        <div className="mb-4 flex flex-wrap items-baseline justify-between gap-2 border-b border-[#E2E8F0] pb-3">
          <div>
            <h3 className="text-sm font-semibold text-[#0F172A]">Heart Rate (BPM)</h3>
            <p className="text-[11px] text-[#475569]">
              Garis putus merah = Adaptive Personal Threshold
            </p>
          </div>
          {bpmStats && (
            <div className="font-mono-num text-[11px] text-[#475569]">
              min {bpmStats.min.toFixed(0)} &middot; avg {bpmStats.avg.toFixed(0)} &middot; max{" "}
              {bpmStats.max.toFixed(0)}
            </div>
          )}
        </div>

        <div className="h-60 w-full">
          {history.length === 0 ? (
            <div className="asha-well flex h-full items-center justify-center rounded text-xs text-[#475569]">
              Menunggu data 1 Hz dari MQTT...
            </div>
          ) : (
            <ResponsiveContainer width="100%" height="100%">
              <LineChart data={history} margin={{ top: 6, right: 12, left: -16, bottom: 0 }}>
                <CartesianGrid stroke="#E2E8F0" strokeDasharray="2 3" vertical={false} />
                <XAxis
                  dataKey="timeLabel"
                  tick={{ fill: "#64748B", fontSize: 10 }}
                  axisLine={{ stroke: "#E2E8F0" }}
                  tickLine={false}
                  minTickGap={28}
                />
                <YAxis
                  domain={[50, 145]}
                  tick={{ fill: "#64748B", fontSize: 10 }}
                  axisLine={false}
                  tickLine={false}
                />
                <Tooltip
                  contentStyle={{
                    backgroundColor: "#FFFFFF",
                    borderColor: "#CBD5E1",
                    borderRadius: "4px",
                    fontSize: "12px",
                    color: "#0F172A",
                    boxShadow: "none",
                  }}
                />
                {bpmLimit !== undefined && (
                  <ReferenceLine
                    y={bpmLimit}
                    stroke="#C81E1E"
                    strokeWidth={1.25}
                    strokeDasharray="4 4"
                    label={{
                      value: `Limit ${bpmLimit.toFixed(0)}`,
                      position: "insideTopRight",
                      fill: "#C81E1E",
                      fontSize: 10,
                    }}
                  />
                )}
                <Line
                  type="monotone"
                  dataKey="bpm"
                  name="BPM"
                  stroke="#0F172A"
                  strokeWidth={1.8}
                  dot={false}
                  isAnimationActive={false}
                />
              </LineChart>
            </ResponsiveContainer>
          )}
        </div>
      </div>

      {/* HRV RMSSD Plotter */}
      <div className="asha-card rounded-xl p-4 sm:p-5">
        <div className="mb-4 flex flex-wrap items-baseline justify-between gap-2 border-b border-[#E2E8F0] pb-3">
          <div>
            <h3 className="text-sm font-semibold text-[#0F172A]">HRV: RMSSD (ms)</h3>
            <p className="text-[11px] text-[#475569]">
              Turun di bawah batas menandakan indikasi stres akut
            </p>
          </div>
          {rmssdStats && (
            <div className="font-mono-num text-[11px] text-[#475569]">
              min {rmssdStats.min.toFixed(0)} &middot; avg {rmssdStats.avg.toFixed(0)} &middot; max{" "}
              {rmssdStats.max.toFixed(0)}
            </div>
          )}
        </div>

        <div className="h-60 w-full">
          {history.length === 0 ? (
            <div className="asha-well flex h-full items-center justify-center rounded text-xs text-[#475569]">
              Menunggu data 1 Hz dari MQTT...
            </div>
          ) : (
            <ResponsiveContainer width="100%" height="100%">
              <LineChart data={history} margin={{ top: 6, right: 12, left: -16, bottom: 0 }}>
                <CartesianGrid stroke="#E2E8F0" strokeDasharray="2 3" vertical={false} />
                <XAxis
                  dataKey="timeLabel"
                  tick={{ fill: "#64748B", fontSize: 10 }}
                  axisLine={{ stroke: "#E2E8F0" }}
                  tickLine={false}
                  minTickGap={28}
                />
                <YAxis
                  domain={[0, 80]}
                  tick={{ fill: "#64748B", fontSize: 10 }}
                  axisLine={false}
                  tickLine={false}
                />
                <Tooltip
                  contentStyle={{
                    backgroundColor: "#FFFFFF",
                    borderColor: "#CBD5E1",
                    borderRadius: "4px",
                    fontSize: "12px",
                    color: "#0F172A",
                    boxShadow: "none",
                  }}
                />
                {rmssdLimit !== undefined && (
                  <ReferenceLine
                    y={rmssdLimit}
                    stroke="#475569"
                    strokeWidth={1.25}
                    strokeDasharray="4 4"
                    label={{
                      value: `Min ${rmssdLimit.toFixed(0)} ms`,
                      position: "insideBottomRight",
                      fill: "#475569",
                      fontSize: 10,
                    }}
                  />
                )}
                <Line
                  type="monotone"
                  dataKey="rmssd"
                  name="RMSSD (ms)"
                  stroke="#0E7490"
                  strokeWidth={1.8}
                  dot={false}
                  isAnimationActive={false}
                />
              </LineChart>
            </ResponsiveContainer>
          )}
        </div>
      </div>
    </section>
  );
}
