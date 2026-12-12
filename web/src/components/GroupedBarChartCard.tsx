"use client";

import React from "react";
import {
  Bar,
  BarChart,
  CartesianGrid,
  Legend,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from "recharts";
import type { StoredSession } from "@/types/asha";

interface GroupedBarChartCardProps {
  sessions: StoredSession[];
}

export function GroupedBarChartCard({ sessions }: GroupedBarChartCardProps) {
  // Take last 6 sessions (or synthesize 6 slots 01-06 matching reference)
  const recentSessions = [...sessions].slice(-6);

  // Fallback slots 01 to 06 if few sessions exist so layout remains crisp
  const barData = [1, 2, 3, 4, 5, 6].map((slotIdx) => {
    const slotStr = String(slotIdx).padStart(2, "0");
    const s = recentSessions[slotIdx - 1];
    if (s) {
      return {
        slot: slotStr,
        label: s.session_id,
        before: Math.round(s.bpm_before),
        after: Math.round(s.bpm_after),
        delta: s.recovery_delta_bpm,
      };
    }
    // Baseline placeholder values when no session has been completed yet
    return {
      slot: slotStr,
      label: `Slot ${slotStr}`,
      before: 0,
      after: 0,
      delta: 0,
    };
  });

  const hasData = recentSessions.length > 0;

  return (
    <div className="flex h-full flex-col justify-between rounded-xl border border-[#DCE4EC] bg-white p-5 shadow-sm">
      <div className="flex items-center justify-between border-b border-[#F0F4F8] pb-3">
        <div>
          <h2 className="text-sm font-semibold text-[#1E293B]">Recovery Sessions (01 — 06)</h2>
          <p className="text-[11px] text-[#64748B]">BPM Pre-intervention (Slate) vs Post-intervention (Rose)</p>
        </div>
        <div className="flex items-center gap-3 text-xs">
          <div className="flex items-center gap-1.5">
            <span className="h-2.5 w-2.5 rounded-sm bg-[#94A3B8]" />
            <span className="text-[#64748B]">Before</span>
          </div>
          <div className="flex items-center gap-1.5">
            <span className="h-2.5 w-2.5 rounded-sm bg-[#FB7185]" />
            <span className="text-[#64748B]">After (Napas)</span>
          </div>
        </div>
      </div>

      <div className="my-2 h-56 w-full">
        {!hasData ? (
          <div className="flex h-full flex-col items-center justify-center rounded-lg bg-[#F8FAFC] p-4 text-center">
            <span className="text-xs font-medium text-[#64748B]">Belum ada riwayat sesi napas.</span>
            <p className="mt-1 text-[11px] text-[#94A3B8]">
              Sesi napas (4-6 atau 4-4-4-4) akan otomatis terekam ke slot 01-06 di sini.
            </p>
          </div>
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={barData} margin={{ top: 12, right: 12, left: -16, bottom: 0 }} barGap={3}>
              <CartesianGrid stroke="#F1F5F9" strokeDasharray="3 3" vertical={false} />
              <XAxis
                dataKey="slot"
                tick={{ fill: "#64748B", fontSize: 11, fontWeight: 500 }}
                axisLine={{ stroke: "#E2E8F0" }}
                tickLine={false}
              />
              <YAxis
                domain={[40, 130]}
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
              {/* Slate bar (Before) matching reference */}
              <Bar dataKey="before" name="Before (bpm)" fill="#94A3B8" radius={[3, 3, 0, 0]} maxBarSize={18} />
              {/* Rose/Pink bar (After) matching reference */}
              <Bar dataKey="after" name="After (bpm)" fill="#FB7185" radius={[3, 3, 0, 0]} maxBarSize={18} />
            </BarChart>
          </ResponsiveContainer>
        )}
      </div>

      {/* Footer slot markers 01 to 06 matching the image bottom ticks */}
      <div className="grid grid-cols-6 gap-1 border-t border-[#F0F4F8] pt-2 text-center font-mono text-[11px] font-semibold text-[#64748B]">
        {["01", "02", "03", "04", "05", "06"].map((slot) => (
          <div key={slot}>{slot}</div>
        ))}
      </div>
    </div>
  );
}
