"use client";

import { useState } from "react";
import type { BrokerStatus } from "@/hooks/useAshaMqtt";

interface StatusHeaderProps {
  brokerUrl: string;
  prefix: string;
  deviceId: string;
  onDeviceIdChange: (next: string) => void;
  brokerStatus: BrokerStatus;
  isDeviceOnline: boolean;
  demoMode: boolean;
  onDemoModeChange: (next: boolean) => void;
}

export function StatusHeader({
  brokerUrl,
  prefix,
  deviceId,
  onDeviceIdChange,
  brokerStatus,
  isDeviceOnline,
  demoMode,
  onDemoModeChange,
}: StatusHeaderProps) {
  const [draftId, setDraftId] = useState(deviceId);

  const handleSubmit = (e: React.FormEvent) => {
    e.preventDefault();
    const cleaned = draftId.trim();
    if (cleaned) onDeviceIdChange(cleaned);
  };

  return (
    <header className="border-b border-[#E4E4DE] bg-white">
      <div className="mx-auto flex max-w-6xl flex-col gap-3 px-4 py-3.5 sm:px-6 lg:flex-row lg:items-center lg:justify-between lg:px-8">
        {/* Left: Brand & Topic */}
        <div className="flex flex-wrap items-baseline gap-x-3 gap-y-1">
          <h1 className="text-base font-bold tracking-tight text-[#141413]">ASHA</h1>
          <span aria-hidden="true" className="text-[#CFCFC7]">
            /
          </span>
          <span className="text-xs font-medium text-[#575752]">
            Biometric &amp; Haptic Monitor
          </span>
          <span className="font-mono-num rounded border border-[#E4E4DE] bg-[#F7F7F5] px-1.5 py-0.5 text-[11px] text-[#575752]">
            {prefix}/{deviceId}
          </span>
        </div>

        {/* Right: Device Switcher, Alert Mode, Connection Status */}
        <div className="flex flex-wrap items-center gap-x-4 gap-y-2 text-xs">
          <form onSubmit={handleSubmit} className="flex items-center">
            <label htmlFor="device-id-input" className="sr-only">
              Device ID
            </label>
            <input
              id="device-id-input"
              value={draftId}
              onChange={(e) => setDraftId(e.target.value)}
              className="font-mono-num h-7 w-24 rounded-l border border-[#CFCFC7] bg-white px-2 text-xs text-[#141413] focus-visible:z-10 focus-visible:border-[#141413] focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413]"
              placeholder="asha-01"
            />
            <button
              type="submit"
              className="h-7 cursor-pointer rounded-r border border-l-0 border-[#CFCFC7] bg-[#F1F1ED] px-2.5 text-xs font-medium text-[#141413] transition-colors hover:bg-[#E4E4DE] focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413]"
            >
              Set
            </button>
          </form>

          <button
            type="button"
            aria-pressed={demoMode}
            onClick={() => onDemoModeChange(!demoMode)}
            className={`h-7 cursor-pointer rounded border px-2.5 text-xs font-medium transition-colors focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413] ${
              demoMode
                ? "border-[#141413] bg-[#141413] text-white"
                : "border-[#CFCFC7] bg-white text-[#575752] hover:text-[#141413]"
            }`}
            title="Mode Demo mengubah ambang eskalasi dari 180 detik ke 20 detik"
          >
            Alert: {demoMode ? "20s (Demo)" : "180s"}
          </button>

          <span
            className="font-mono-num hidden text-[11px] text-[#575752] xl:inline"
            title={brokerUrl}
          >
            MQTT: {brokerStatus}
          </span>

          <span
            role="status"
            aria-atomic="true"
            className="inline-flex items-center gap-1.5 font-medium text-[#141413]"
          >
            <span
              aria-hidden="true"
              className={`h-2 w-2 rounded-full ${
                isDeviceOnline ? "bg-[#15803D]" : "bg-[#C81E1E]"
              }`}
            />
            <span>{isDeviceOnline ? "Online" : "Offline (>5s)"}</span>
          </span>
        </div>
      </div>
    </header>
  );
}
