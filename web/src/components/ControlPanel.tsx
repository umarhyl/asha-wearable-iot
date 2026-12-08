"use client";

import { useState } from "react";
import type { BreathPattern, CommandPayload } from "@/types/asha";

interface ControlPanelProps {
  disabled: boolean;
  lastCommandAt: string | null;
  onSendCommand: (cmd: CommandPayload) => boolean;
}

const PWM_PRESETS = [40, 60, 80, 100];

export function ControlPanel({ disabled, lastCommandAt, onSendCommand }: ControlPanelProps) {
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
      className="swiss-panel flex h-full flex-col justify-between rounded-md p-4 sm:p-5"
    >
      <div className="flex flex-wrap items-baseline justify-between gap-2 border-b border-[#E4E4DE] pb-3">
        <h2 className="text-sm font-semibold text-[#141413]">Kontrol Gelang (MQTT Command)</h2>
        <span className="font-mono-num text-[11px] text-[#575752]">
          {feedback ?? (lastCommandAt ? `Last sent ${lastCommandAt}` : "Ready")}
        </span>
      </div>

      <div className="mt-4 grid grid-cols-1 gap-5 sm:grid-cols-2">
        {/* PWM Intensity */}
        <div>
          <div className="flex items-center justify-between text-xs">
            <label htmlFor="pwm-slider" className="font-medium text-[#141413]">
              Intensitas Motor PWM
            </label>
            <span className="font-mono-num font-semibold text-[#141413]">{pwmIntensity}%</span>
          </div>
          <input
            id="pwm-slider"
            type="range"
            min={0}
            max={100}
            step={5}
            value={pwmIntensity}
            onChange={(e) => setPwmIntensity(Number(e.target.value))}
            className="swiss-range mt-3 w-full focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413]"
          />
          <div className="mt-2.5 grid grid-cols-4 gap-1.5">
            {PWM_PRESETS.map((val) => (
              <button
                key={val}
                type="button"
                onClick={() => setPwmIntensity(val)}
                className={`font-mono-num cursor-pointer rounded border py-1 text-[11px] font-medium transition-colors focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413] ${
                  pwmIntensity === val
                    ? "border-[#141413] bg-[#141413] text-white"
                    : "border-[#E4E4DE] bg-[#F7F7F5] text-[#575752] hover:border-[#CFCFC7] hover:text-[#141413]"
                }`}
              >
                {val}%
              </button>
            ))}
          </div>
        </div>

        {/* Breath Pattern */}
        <div>
          <div className="text-xs font-medium text-[#141413]">Pola Napas Haptik</div>
          <div className="mt-2.5 grid grid-cols-2 gap-2">
            {(["4-6", "4-4-4-4"] as BreathPattern[]).map((pattern) => {
              const active = breathPattern === pattern;
              return (
                <button
                  key={pattern}
                  type="button"
                  aria-pressed={active}
                  onClick={() => setBreathPattern(pattern)}
                  className={`cursor-pointer rounded border px-3 py-2 text-left transition-colors focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413] ${
                    active
                      ? "border-[#141413] bg-[#141413] text-white"
                      : "border-[#E4E4DE] bg-[#F7F7F5] text-[#141413] hover:border-[#CFCFC7]"
                  }`}
                >
                  <div className="font-mono-num text-xs font-semibold">{pattern}</div>
                  <div
                    className={`mt-0.5 text-[10px] ${
                      active ? "text-neutral-300" : "text-[#575752]"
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
      <div className="mt-5 flex flex-wrap items-center gap-2 border-t border-[#E4E4DE] pt-4">
        <button
          type="button"
          disabled={disabled}
          onClick={() => dispatch({ trigger_relaxation: true }, "Trigger Relaxation")}
          className="cursor-pointer rounded bg-[#D9531E] px-3.5 py-2 text-xs font-semibold text-white transition-colors hover:bg-[#B84315] focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[#D9531E]/50 disabled:cursor-not-allowed disabled:opacity-45"
        >
          Trigger Relaxation
        </button>
        <button
          type="button"
          disabled={disabled}
          onClick={() => dispatch({ recalibrate_baseline: true }, "Recalibrate 30s")}
          className="cursor-pointer rounded border border-[#141413] bg-white px-3.5 py-2 text-xs font-semibold text-[#141413] transition-colors hover:bg-[#F1F1ED] focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413] disabled:cursor-not-allowed disabled:opacity-45"
        >
          Recalibrate Baseline (30s)
        </button>
        <button
          type="button"
          disabled={disabled}
          onClick={() => dispatch({}, `PWM ${pwmIntensity}% / ${breathPattern}`)}
          className="cursor-pointer rounded border border-[#CFCFC7] bg-[#F7F7F5] px-3.5 py-2 text-xs font-medium text-[#141413] transition-colors hover:bg-[#ECECE7] focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413] disabled:cursor-not-allowed disabled:opacity-45"
        >
          Simpan Konfigurasi
        </button>
      </div>
    </section>
  );
}
