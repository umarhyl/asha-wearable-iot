"use client";

import React from "react";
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

interface DualLineChartCardProps {
  history: TelemetryPoint[];
  latest: TelemetryPayload | null;
}

export function DualLineChartCard({ history, latest }: DualLineChartCardProps) {
  // Take last 24-30 points for crisp visual
  const displayData = history.slice(-30);

  return (
    <div className="flex h-full flex-col justify-between rounded-xl border border-[#DCE4EC] bg-white p-5 shadow-sm">
      <div className="flex flex-wrap items-center justify-between gap-2 border-b border-[#F0F4F8] pb-3">
        <div>
          <h2 className="text-sm font-semibold text-[#1E293B]">Biometric Trajectory</h2>
          <p className="text-[11px] text-[#64748B]">BPM (Pink) vs HRV RMSSD (Cyan)</p>
        </div>
        <div className="flex items-center gap-4 text-xs">
          <div className="flex items-center gap-1.5">
            <span className="h-2.5 w-2.5 rounded-full bg-[#EC4899]" />
            <span className="text-[#64748B]">BPM ({latest?.bpm ? latest.bpm.toFixed(1) : "--"})</span>
          </div>
          <div className="flex items-center gap-1.5">
            <span className="h-2.5 w-2.5 rounded-full bg-[#06B6D4]" />
            <span className="text-[#64748B]">RMSSD ({latest?.rmssd ? latest.rmssd.toFixed(1) : "--"} ms)</span>
          </div>
        </div>
      </div>

      <div className="relative my-2 h-56 w-full">
        {displayData.length === 0 ? (
          <div className="flex h-full items-center justify-center rounded-lg bg-[#F8FAFC] text-xs text-[#94A3B8]">
            Menunggu data MQTT telemetri...
          </div>
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <LineChart data={displayData} margin={{ top: 12, right: 12, left: -16, bottom: 0 }}>
              {/* Vertical subtle guides matching reference */}
              <CartesianGrid stroke="#F1F5F9" strokeDasharray="3 3" vertical={true} horizontal={true} />
              <XAxis
                dataKey="timeLabel"
                tick={{ fill: "#94A3B8", fontSize: 10 }}
                axisLine={{ stroke: "#E2E8F0" }}
                tickLine={false}
                minTickGap={25}
              />
              <YAxis
                domain={[20, 140]}
                tick={{ fill: "#94A3B8", fontSize: 10 }}
                axisLine={false}
                tickLine={false}
              />
              <Tooltip
                contentStyle={{
                  backgroundColor: "#FFFFFF",
                  borderColor: "#E2E8F0",
                  borderRadius: "8px",
                  fontSize: "12px",
                  color: "#0F172A",
                  boxShadow: "0 4px 6px -1px rgb(0 0 0 / 0.1)",
                }}
              />
              {latest?.personal_threshold_bpm && (
                <ReferenceLine
                  y={latest.personal_threshold_bpm}
                  stroke="#F43F5E"
                  strokeDasharray="3 3"
                  strokeOpacity={0.6}
                />
              )}
              {/* Pink smooth curve matching reference top-right chart */}
              <Line
                type="monotone"
                dataKey="bpm"
                name="BPM"
                stroke="#EC4899"
                strokeWidth={2}
                dot={{ r: 2.5, fill: "#EC4899", strokeWidth: 0 }}
                activeDot={{ r: 5, fill: "#BE185D" }}
                isAnimationActive={false}
              />
              {/* Cyan smooth curve matching reference */}
              <Line
                type="monotone"
                dataKey="rmssd"
                name="RMSSD (ms)"
                stroke="#06B6D4"
                strokeWidth={2}
                dot={{ r: 2.5, fill: "#06B6D4", strokeWidth: 0 }}
                activeDot={{ r: 5, fill: "#0E7490" }}
                isAnimationActive={false}
              />
            </LineChart>
          </ResponsiveContainer>
        )}
      </div>

      {/* Step tags 01, 02, 03, 04 like the reference */}
      <div className="grid grid-cols-4 gap-2 border-t border-[#F0F4F8] pt-2">
        {["01 Baseline", "02 Monitoring", "03 Pacing", "04 Recovery"].map((step, idx) => (
          <div
            key={step}
            className="rounded bg-[#F8FAFC] py-1 text-center font-mono text-[10px] font-medium text-[#64748B]"
          >
            {step}
          </div>
        ))}
      </div>
    </div>
  );
}
