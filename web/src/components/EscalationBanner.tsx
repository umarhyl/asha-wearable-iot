"use client";

import { useState } from "react";
import type { AlertResponse } from "@/types/asha";

interface EscalationBannerProps {
  highStressSec: number;
  escalationLimitSec: number;
  lastAlert: AlertResponse | null;
  onSendTestAlert: () => Promise<AlertResponse>;
}

export function EscalationBanner({
  highStressSec,
  escalationLimitSec,
  lastAlert,
  onSendTestAlert,
}: EscalationBannerProps) {
  const [sending, setSending] = useState(false);

  const handleTest = async () => {
    setSending(true);
    try {
      await onSendTestAlert();
    } finally {
      setSending(false);
    }
  };

  const progressPct = Math.min(100, Math.round((highStressSec / escalationLimitSec) * 100));
  const isEscalating = highStressSec > 0;

  return (
    <section
      aria-label="Eskalasi Notifikasi"
      className={`flex h-full flex-col justify-between rounded-md border p-4 sm:p-5 ${
        isEscalating
          ? "border-[#C81E1E] bg-[#FEF2F2]"
          : "swiss-panel"
      }`}
    >
      <div>
        <div className="flex items-baseline justify-between gap-2 border-b border-[#E4E4DE] pb-3">
          <h2 className="text-sm font-semibold text-[#141413]">Eskalasi Alert</h2>
          <span className="font-mono-num text-[11px] text-[#575752]">
            Telegram / Discord
          </span>
        </div>

        <div className="mt-4">
          <div className="flex items-baseline justify-between text-xs">
            <span className="text-[#575752]">
              {isEscalating ? "HIGH_STRESS bertahan" : "Watchdog timer"}
            </span>
            <span
              className={`font-mono-num font-semibold ${
                isEscalating ? "text-[#C81E1E]" : "text-[#141413]"
              }`}
            >
              {highStressSec}s / {escalationLimitSec}s
            </span>
          </div>
          <div className="mt-2 h-1.5 w-full bg-[#E4E4DE]">
            <div
              className={`h-full transition-all duration-200 ${
                isEscalating ? "bg-[#C81E1E]" : "bg-[#141413]"
              }`}
              style={{ width: `${isEscalating ? Math.max(4, progressPct) : 0}%` }}
            />
          </div>
          <p className="mt-2 text-[11px] text-[#575752]">
            Notifikasi terkirim otomatis jika stres tinggi tidak turun melewati{" "}
            <span className="font-mono-num font-medium text-[#141413]">{escalationLimitSec}s</span>.
          </p>
        </div>
      </div>

      <div className="mt-4 flex flex-col gap-2.5 border-t border-[#E4E4DE] pt-3.5">
        {lastAlert && (
          <div className="font-mono-num rounded border border-[#E4E4DE] bg-[#F7F7F5] px-2.5 py-1.5 text-[11px] text-[#141413]">
            [{new Date(lastAlert.sent_at).toLocaleTimeString("id-ID", { hour12: false })}]{" "}
            {lastAlert.delivered ? (
              <span className="font-semibold text-[#15803D]">
                OK ({lastAlert.channels.filter((c) => c.ok).map((c) => c.channel).join(", ")})
              </span>
            ) : lastAlert.reason === "NO_CHANNELS_CONFIGURED" ? (
              <span className="text-[#B45309]">Isi webhook/token di web/.env.local</span>
            ) : (
              <span className="text-[#C81E1E]">Gagal ({lastAlert.reason ?? "error"})</span>
            )}
          </div>
        )}

        <div className="flex items-center justify-between gap-2">
          <span className="text-[11px] text-[#575752]">POST /api/alert</span>
          <button
            type="button"
            disabled={sending}
            onClick={handleTest}
            className="cursor-pointer rounded border border-[#CFCFC7] bg-white px-3 py-1.5 text-xs font-medium text-[#141413] transition-colors hover:border-[#141413] hover:bg-[#F7F7F5] focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413] disabled:cursor-not-allowed disabled:opacity-45"
          >
            {sending ? "Mengirim..." : "Uji Kirim Alert"}
          </button>
        </div>
      </div>
    </section>
  );
}
