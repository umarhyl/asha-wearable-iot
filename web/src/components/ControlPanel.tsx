"use client";

import { useState } from "react";
import type { BreathPattern, CommandPayload } from "@/types/asha";

interface ControlPanelProps {
  /** When set, command buttons are disabled and this text explains why. */
  disabledReason: string | null;
  lastCommandAt: string | null;
  onSendCommand: (cmd: CommandPayload) => boolean;
}

const PWM_PRESETS = [40, 60, 80, 100];

export function ControlPanel({ disabledReason, lastCommandAt, onSendCommand }: ControlPanelProps) {
  const disabled = disabledReason !== null;
  const [pwmIntensity, setPwmIntensity] = useState(80);
  const [breathPattern, setBreathPattern] = useState<BreathPattern>("4-6");
  const [feedback, setFeedback] = useState<string | null>(null);

  const dispatch = (overrides: Partial<CommandPayload>, label: string) => {
    const ok = onSendCommand({
      action: "UPDATE_CONFIG",
      pwm_intensity: pwmIntensity,
      breath_pattern: breathPattern,
      trigger_relaxation: false,
      recalibrate_baseline: false,
      ...overrides,
    });
    setFeedback(ok ? `Terkirim: ${label}` : "Broker MQTT belum tersambung");
  };

  return (
    <section
      aria-label="Kontrol Perangkat"
      className="asha-card flex h-full flex-col p-5"
    >
      <div className="flex flex-wrap items-baseline justify-between gap-2 border-b border-[#E2E8F0] pb-3">
        <h3 className="text-sm font-semibold text-[#0F172A]">Perintah ke gelang</h3>
        <span
          role="status"
          className={`font-mono-num text-[11px] ${disabled ? "font-semibold text-[#B91C1C]" : "text-[#475569]"}`}
        >
          {disabledReason ??
            feedback ??
            (lastCommandAt ? `Terakhir dikirim ${lastCommandAt}` : "Siap mengirim")}
        </span>
      </div>

      <div className="mt-4 grid grid-cols-1 gap-5 sm:grid-cols-2">
        {/* PWM Intensity */}
        <div>
          <div className="flex items-center justify-between text-xs">
            <label htmlFor="pwm-slider" className="font-medium text-[#0F172A]">
              Intensitas Motor PWM
            </label>
            <span className="font-mono-num font-semibold text-[#0F172A]">{pwmIntensity}%</span>
          </div>
          <input
            id="pwm-slider"
            type="range"
            min={0}
            max={100}
            step={5}
            value={pwmIntensity}
            onChange={(e) => setPwmIntensity(Number(e.target.value))}
            className="asha-range mt-3 w-full focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#0F172A]"
          />
          <div className="mt-2.5 grid grid-cols-4 gap-1.5">
            {PWM_PRESETS.map((val) => (
              <button
                key={val}
                type="button"
                onClick={() => setPwmIntensity(val)}
                className={`font-mono-num min-h-11 cursor-pointer rounded-lg border py-1 text-[11px] lg:min-h-8 font-medium transition-colors focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#0F172A] ${
                  pwmIntensity === val
                    ? "border-[#0F172A] bg-[#0F172A] text-white"
                    : "border-[#E2E8F0] bg-[#F8FAFC] text-[#475569] hover:border-[#CBD5E1] hover:text-[#0F172A]"
                }`}
              >
                {val}%
              </button>
            ))}
          </div>
        </div>

        {/* Breath Pattern */}
        <div>
          <div className="text-xs font-medium text-[#0F172A]">Pola Napas Haptik</div>
          <div className="mt-2.5 grid grid-cols-2 gap-2">
            {(["4-6", "4-4-4-4"] as BreathPattern[]).map((pattern) => {
              const active = breathPattern === pattern;
              return (
                <button
                  key={pattern}
                  type="button"
                  aria-pressed={active}
                  onClick={() => setBreathPattern(pattern)}
                  className={`min-h-11 cursor-pointer rounded-lg border px-3 py-2 text-left transition-colors focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#0F172A] ${
                    active
                      ? "border-[#0F172A] bg-[#0F172A] text-white"
                      : "border-[#E2E8F0] bg-[#F8FAFC] text-[#0F172A] hover:border-[#CBD5E1]"
                  }`}
                >
                  <div className="font-mono-num text-xs font-semibold">{pattern}</div>
                  <div
                    className={`mt-0.5 text-[10px] ${
                      active ? "text-neutral-300" : "text-[#475569]"
                    }`}
                  >
                    {pattern === "4-6" ? "Resonant 0.1 Hz" : "Box Breathing"}
                  </div>
                </button>
              );
            })}
          </div>
        </div>
      </div>

      {/* Action Buttons */}
      <div className="mt-5 flex flex-wrap items-center gap-2 border-t border-[#E2E8F0] pt-4">
        <button
          type="button"
          disabled={disabled}
          onClick={() => dispatch({ trigger_relaxation: true }, "Trigger Relaxation")}
          className="min-h-11 cursor-pointer rounded-lg bg-[#0369A1] px-3.5 py-2 lg:min-h-9 text-xs font-semibold text-white transition-colors hover:bg-[#075985] focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[#0F172A] disabled:cursor-not-allowed disabled:opacity-45"
        >
          Trigger Relaxation
        </button>
        <button
          type="button"
          disabled={disabled}
          onClick={() => dispatch({ recalibrate_baseline: true }, "Recalibrate 30s")}
          className="min-h-11 cursor-pointer rounded-lg border border-[#0F172A] bg-white px-3.5 py-2 lg:min-h-9 text-xs font-semibold text-[#0F172A] transition-colors hover:bg-[#F1F5F9] focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#0F172A] disabled:cursor-not-allowed disabled:opacity-45"
        >
          Recalibrate Baseline (30s)
        </button>
        <button
          type="button"
          disabled={disabled}
          onClick={() => dispatch({}, `PWM ${pwmIntensity}% / ${breathPattern}`)}
          className="min-h-11 cursor-pointer rounded-lg border border-[#CBD5E1] bg-[#F8FAFC] px-3.5 py-2 lg:min-h-9 text-xs font-medium text-[#0F172A] transition-colors hover:bg-[#E2E8F0] focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#0F172A] disabled:cursor-not-allowed disabled:opacity-45"
        >
          Simpan Konfigurasi
        </button>
      </div>
    </section>
  );
}
