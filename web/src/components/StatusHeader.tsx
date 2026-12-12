"use client";

import { useEffect, useState } from "react";
import type { BrokerStatus } from "@/hooks/useAshaMqtt";

const BROKER_LABEL: Record<BrokerStatus, string> = {
  connecting: "menyambung...",
  connected: "tersambung",
  reconnecting: "menyambung ulang...",
  disconnected: "terputus",
};

interface StatusHeaderProps {
  brokerUrl: string;
  prefix: string;
  deviceId: string;
  onDeviceIdChange: (next: string) => void;
  brokerStatus: BrokerStatus;
  isDeviceOnline: boolean;
  demoMode: boolean;
  onDemoModeChange: (next: boolean) => void;
  menuOpen: boolean;
  onMenuToggle: () => void;
  menuButtonRef: React.RefObject<HTMLButtonElement | null>;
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
  menuOpen,
  onMenuToggle,
  menuButtonRef,
}: StatusHeaderProps) {
  const [draftId, setDraftId] = useState(deviceId);

  useEffect(() => setDraftId(deviceId), [deviceId]);

  const handleSubmit = (e: React.FormEvent) => {
    e.preventDefault();
    const cleaned = draftId.trim();
    if (cleaned) onDeviceIdChange(cleaned);
  };

  return (
    <header className="sticky top-0 z-40 border-b border-[#B9D4EE] bg-[var(--shell-bar)]">
      <div className="flex flex-wrap items-center gap-x-5 gap-y-2 px-4 py-2.5 sm:px-6 lg:pl-6">
        <div className="flex min-w-0 flex-1 items-center gap-3">
          <button
            ref={menuButtonRef}
            type="button"
            onClick={onMenuToggle}
            aria-expanded={menuOpen}
            aria-controls="asha-nav"
            className="inline-flex h-11 items-center rounded-lg border border-[#9EC2E6] bg-white/70 px-3 text-xs font-semibold text-[var(--ink)] hover:bg-white active:bg-[#E5F0FB] focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[var(--action)] lg:hidden"
          >
            {menuOpen ? "Tutup" : "Menu"}
          </button>
          <div className="min-w-0">
            <h1 className="text-base font-bold tracking-tight text-[var(--ink)]">ASHA</h1>
            <p className="truncate text-[11px] text-[#334155]">
              Monitor biometrik &amp; haptik &middot;{" "}
              <span className="font-mono-num">
                {prefix}/{deviceId}
              </span>
            </p>
          </div>
            <span
              role="status"
              aria-atomic="true"
              className={`ml-auto inline-flex shrink-0 items-center gap-1.5 rounded-md px-2 py-1 text-xs font-semibold ${
                isDeviceOnline ? "bg-[#DCFCE7] text-[#166534]" : "bg-[#FEE2E2] text-[#991B1B]"
              }`}
            >
              <span
                aria-hidden="true"
                className={`h-2 w-2 rounded-full ${isDeviceOnline ? "bg-[#16A34A]" : "bg-[#DC2626]"}`}
              />
              {isDeviceOnline ? "Perangkat online" : "Perangkat offline"}
            </span>
        </div>

        <div className="flex w-full flex-wrap items-center gap-x-4 gap-y-2 text-xs lg:w-auto">
          <form onSubmit={handleSubmit} className="flex items-center">
            <label htmlFor="device-id-input" className="mr-2 font-medium text-[#334155]">
              Device
            </label>
            <input
              id="device-id-input"
              value={draftId}
              onChange={(e) => setDraftId(e.target.value)}
              className="font-mono-num h-11 w-28 rounded-l-lg border border-[#9EC2E6] bg-white px-2 text-xs text-[var(--ink)] focus-visible:z-10 focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[var(--action)] lg:h-8"
              placeholder="asha-01"
            />
            <button
              type="submit"
              className="h-11 rounded-r-lg border border-l-0 border-[#9EC2E6] bg-white/70 px-3 text-xs font-semibold text-[var(--ink)] hover:bg-white active:bg-[#E5F0FB] focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[var(--action)] lg:h-8"
            >
              Ganti
            </button>
          </form>

          <button
            type="button"
            aria-pressed={demoMode}
            onClick={() => onDemoModeChange(!demoMode)}
            className={`h-11 rounded-lg border px-3 text-xs font-semibold focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[var(--action)] lg:h-8 ${
              demoMode
                ? "border-[var(--action)] bg-[var(--action)] text-white hover:bg-[#075985]"
                : "border-[#9EC2E6] bg-white/70 text-[var(--ink)] hover:bg-white"
            }`}
            title="Mode demo menurunkan ambang eskalasi dari 180 detik ke 20 detik"
          >
            Eskalasi {demoMode ? "20 dtk (demo)" : "180 dtk"}
          </button>

          <span
            className={`font-mono-num text-[11px] ${
              brokerStatus === "connected" ? "text-[#334155]" : "font-semibold text-[#B91C1C]"
            }`}
            title={brokerUrl}
          >
            Broker {BROKER_LABEL[brokerStatus]}
          </span>

        </div>
      </div>
    </header>
  );
}
