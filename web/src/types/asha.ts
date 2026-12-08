export type StressLevel =
  | "CALIBRATING"
  | "CALM"
  | "ACTIVE_EXERCISE"
  | "ELEVATED"
  | "HIGH_STRESS"
  | "HAPTIC_BREATHING";

export type MotionState = "STILL" | "MOVING";

export type BreathPhase = "NONE" | "INHALE" | "HOLD_IN" | "EXHALE" | "HOLD_OUT";

export type BreathPattern = "4-6" | "4-4-4-4";

export type TriggerType = "AUTO" | "MANUAL" | "REMOTE";

export interface TelemetryPayload {
  device_id: string;
  timestamp: number;
  bpm: number;
  rmssd: number;
  accel_mag: number;
  motion_state: MotionState;
  stress_level: StressLevel;
  personal_threshold_bpm: number;
  personal_threshold_rmssd: number;
  haptic_active: boolean;
  breath_phase: BreathPhase;
}

export interface TelemetryPoint extends TelemetryPayload {
  timeLabel: string;
}

export interface SessionPayload {
  device_id: string;
  session_id: string;
  trigger_type: TriggerType;
  duration_sec: number;
  bpm_before: number;
  bpm_after: number;
  rmssd_before: number;
  rmssd_after: number;
  recovery_delta_bpm: number;
  recovery_delta_rmssd: number;
}

export interface StoredSession extends SessionPayload {
  recorded_at: string;
}

export interface CommandPayload {
  action: "UPDATE_CONFIG";
  pwm_intensity: number;
  breath_pattern: BreathPattern;
  trigger_relaxation: boolean;
  recalibrate_baseline: boolean;
}

export interface AlertRequest {
  device_id: string;
  duration_sec: number;
  bpm: number;
  rmssd: number;
  stress_level: string;
  is_test?: boolean;
}

export interface AlertResponse {
  delivered: boolean;
  throttled?: boolean;
  reason?: string;
  channels: { channel: "telegram" | "discord"; ok: boolean; detail?: string }[];
  sent_at: string;
}
