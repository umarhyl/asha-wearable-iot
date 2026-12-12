"use client";

import React from "react";
import { Cell, Pie, PieChart, ResponsiveContainer, Tooltip } from "recharts";
import type { StressLevel, TelemetryPoint } from "@/types/asha";

interface DonutChartCardProps {
  history: TelemetryPoint[];
  currentLevel?: StressLevel;
}

export function DonutChartCard({ history, currentLevel }: DonutChartCardProps) {
  // Compute state distribution across the received history window
  const counts: Record<string, number> = {
    CALM: 0,
    ELEVATED: 0,
    HIGH_STRESS: 0,
    HAPTIC_BREATHING: 0,
  };

  history.forEach((pt) => {
    if (pt.stress_level === "CALM" || pt.stress_level === "ACTIVE_EXERCISE") {
      counts.CALM += 1;
    } else if (pt.stress_level === "ELEVATED") {
      counts.ELEVATED += 1;
    } else if (pt.stress_level === "HIGH_STRESS") {
      counts.HIGH_STRESS += 1;
    } else if (pt.stress_level === "HAPTIC_BREATHING") {
      counts.HAPTIC_BREATHING += 1;
    }
  });

  const total = history.length;

  // Colors matching the reference image palette: Teal/Cyan, Rose/Coral, Dark Slate
  const data = [
    {
      name: "Calm / Baseline",
      value: total > 0 ? counts.CALM : 65,
      color: "#06B6D4", // Cyan matching reference ring segment
    },
    {
      name: "Elevated / Stress",
      value: total > 0 ? counts.ELEVATED + counts.HIGH_STRESS : 25,
      color: "#FB7185", // Rose / Coral matching reference ring segment
    },
    {
      name: "Intervention / Pacing",
      value: total > 0 ? counts.HAPTIC_BREATHING : 10,
      color: "#1E293B", // Dark Slate matching reference ring segment
    },
  ];

  return (
    <div className="flex h-full flex-col justify-between rounded-xl border border-[#DCE4EC] bg-white p-5 shadow-sm">
      <div className="flex items-center justify-between border-b border-[#F0F4F8] pb-3">
        <div>
          <h2 className="text-sm font-semibold text-[#1E293B]">Stress Distribution</h2>
          <p className="text-[11px] text-[#64748B]">State occupancy in telemetry window</p>
        </div>
        <span className="font-mono text-xs font-medium text-[#64748B]">
          {total} pts
        </span>
      </div>

      <div className="my-auto flex flex-col items-center justify-center">
        <div className="relative h-44 w-44">
          <ResponsiveContainer width="100%" height="100%">
            <PieChart>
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
              {/* Donut ring matching bottom right of reference */}
              <Pie
                data={data}
                innerRadius={52}
                outerRadius={74}
                paddingAngle={4}
                dataKey="value"
                strokeWidth={0}
                isAnimationActive={false}
              >
                {data.map((entry, index) => (
                  <Cell key={`cell-${index}`} fill={entry.color} />
                ))}
              </Pie>
            </PieChart>
          </ResponsiveContainer>
          {/* Center hole text */}
          <div className="pointer-events-none absolute inset-0 flex flex-col items-center justify-center">
            <span className="font-mono text-lg font-bold text-[#0F172A]">
              {total > 0 ? Math.round((counts.CALM / total) * 100) : 75}%
            </span>
            <span className="text-[10px] uppercase tracking-wider text-[#64748B]">
              Calm Ratio
            </span>
          </div>
        </div>
      </div>

      {/* Legend items */}
      <div className="grid grid-cols-3 gap-2 border-t border-[#F0F4F8] pt-3 text-[11px]">
        <div className="flex items-center gap-1.5">
          <span className="h-2 w-2 rounded-full bg-[#06B6D4]" />
          <span className="text-[#64748B] truncate">Tenang</span>
        </div>
        <div className="flex items-center gap-1.5">
          <span className="h-2 w-2 rounded-full bg-[#FB7185]" />
          <span className="text-[#64748B] truncate">Stres</span>
        </div>
        <div className="flex items-center gap-1.5">
          <span className="h-2 w-2 rounded-full bg-[#1E293B]" />
          <span className="text-[#64748B] truncate">Napas</span>
        </div>
      </div>
    </div>
  );
}
