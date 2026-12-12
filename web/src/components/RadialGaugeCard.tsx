"use client";

import React from "react";
import type { StressLevel, TelemetryPayload } from "@/types/asha";

interface RadialGaugeCardProps {
  latest: TelemetryPayload | null;
  isDeviceOnline: boolean;
}

export function RadialGaugeCard({ latest, isDeviceOnline }: RadialGaugeCardProps) {
  // Value: current BPM or baseline delta
  const bpm = latest && isDeviceOnline ? latest.bpm : 0;
  const minBpm = 40;
  const maxBpm = 160;
  const clampedBpm = Math.max(minBpm, Math.min(maxBpm, bpm));
  const ratio = (clampedBpm - minBpm) / (maxBpm - minBpm);

  // SVG Gauge geometry (semicircle arc from -180 deg to 0 deg)
  const cx = 130;
  const cy = 130;
  const r = 90;
  const strokeWidth = 16;

  // Semicircle arc length = PI * r
  const arcLength = Math.PI * r;
  const dashOffset = arcLength * (1 - ratio);

  // Angle in degrees for pointer: -180 deg (left) to 0 deg (right)
  const angleDeg = -180 + ratio * 180;
  const angleRad = (angleDeg * Math.PI) / 180;
  const needleLength = 70;
  const nx = cx + needleLength * Math.cos(angleRad);
  const ny = cy + needleLength * Math.sin(angleRad);

  return (
    <div className="flex h-full flex-col justify-between rounded-xl border border-[#DCE4EC] bg-white p-5 shadow-sm">
      <div className="flex items-center justify-between border-b border-[#F0F4F8] pb-3">
        <div>
          <h2 className="text-sm font-semibold text-[#1E293B]">Heart Rate Monitor</h2>
          <p className="text-[11px] text-[#64748B]">Real-time optical PPG sensor (100 Hz)</p>
        </div>
        <span
          className={`font-mono-num rounded-md px-2 py-0.5 text-xs font-semibold ${
            !isDeviceOnline
              ? "bg-[#F1F5F9] text-[#94A3B8]"
              : latest?.stress_level === "HIGH_STRESS"
                ? "bg-[#FEE2E2] text-[#DC2626]"
                : latest?.stress_level === "ELEVATED"
                  ? "bg-[#FEF3C7] text-[#D97706]"
                  : "bg-[#DCFCE7] text-[#16A34A]"
          }`}
        >
          {isDeviceOnline ? latest?.stress_level ?? "STANDBY" : "OFFLINE"}
        </span>
      </div>

      {/* Semicircle Gauge Visual matching the reference image */}
      <div className="my-auto flex flex-col items-center justify-center pt-2">
        <svg
          viewBox="0 0 260 160"
          className="h-44 w-full max-w-[260px] overflow-visible"
          aria-label={`Gauge BPM: ${bpm.toFixed(1)}`}
        >
          <defs>
            {/* Gradient arc matching reference: Orange/Yellow -> Green */}
            <linearGradient id="gaugeGradient" x1="0%" y1="0%" x2="100%" y2="0%">
              <stop offset="0%" stopColor="#EF4444" />
              <stop offset="35%" stopColor="#F59E0B" />
              <stop offset="70%" stopColor="#EAB308" />
              <stop offset="100%" stopColor="#22C55E" />
            </linearGradient>
            <filter id="needleShadow" x="-20%" y="-20%" width="140%" height="140%">
              <feDropShadow dx="0" dy="2" stdDeviation="2" floodOpacity="0.2" />
            </filter>
          </defs>

          {/* Background Track Arc */}
          <path
            d="M 40 130 A 90 90 0 0 1 220 130"
            fill="none"
            stroke="#E2E8F0"
            strokeWidth={strokeWidth}
            strokeLinecap="round"
          />

          {/* Active Gradient Arc */}
          <path
            d="M 40 130 A 90 90 0 0 1 220 130"
            fill="none"
            stroke="url(#gaugeGradient)"
            strokeWidth={strokeWidth}
            strokeLinecap="round"
            strokeDasharray={arcLength}
            strokeDashoffset={dashOffset}
            className="transition-all duration-300 ease-out"
          />

          {/* Needle Indicator */}
          {latest && isDeviceOnline && (
            <g filter="url(#needleShadow)">
              <line
                x1={cx}
                y1={cy}
                x2={nx}
                y2={ny}
                stroke="#1E293B"
                strokeWidth="3.5"
                strokeLinecap="round"
                className="transition-all duration-300 ease-out"
              />
              <circle cx={cx} cy={cy} r="6" fill="#1E293B" />
              <circle cx={cx} cy={cy} r="2.5" fill="#FFFFFF" />
            </g>
          )}

          {/* Center Gauge Value Pill like reference (00.00) */}
          <g transform={`translate(${cx}, ${cy + 16})`}>
            <text
              textAnchor="middle"
              className="font-mono-num text-2xl font-bold fill-[#0F172A]"
              style={{ fontVariantNumeric: "tabular-nums" }}
            >
              {latest && isDeviceOnline ? latest.bpm.toFixed(2) : "00.00"}
            </text>
            <text
              y="14"
              textAnchor="middle"
              className="text-[10px] font-medium fill-[#64748B] uppercase tracking-wider"
            >
              BPM
            </text>
          </g>
        </svg>
      </div>

      {/* Bottom Sub-stats */}
      <div className="mt-2 grid grid-cols-2 gap-2 border-t border-[#F0F4F8] pt-3 text-xs">
        <div className="rounded-lg bg-[#F8FAFC] p-2 text-center">
          <span className="block text-[10px] uppercase tracking-wider text-[#64748B]">
            Threshold Limit
          </span>
          <span className="font-mono-num font-semibold text-[#0F172A]">
            {latest ? `${latest.personal_threshold_bpm.toFixed(1)} bpm` : "--"}
          </span>
        </div>
        <div className="rounded-lg bg-[#F8FAFC] p-2 text-center">
          <span className="block text-[10px] uppercase tracking-wider text-[#64748B]">
            Motion Gating
          </span>
          <span
            className={`font-mono-num font-semibold ${
              latest?.motion_state === "MOVING" ? "text-[#0284C7]" : "text-[#16A34A]"
            }`}
          >
            {latest ? `${latest.motion_state} (${latest.accel_mag.toFixed(2)}g)` : "--"}
          </span>
        </div>
      </div>
    </div>
  );
}
