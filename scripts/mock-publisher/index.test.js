import test from "node:test";
import assert from "node:assert/strict";
import { createSimulator, getBreathPhase } from "./index.js";

test("breath phase follows 4-6 and 4-4-4-4 timings", () => {
  assert.equal(getBreathPhase(0, "4-6"), "INHALE");
  assert.equal(getBreathPhase(3, "4-6"), "INHALE");
  assert.equal(getBreathPhase(4, "4-6"), "EXHALE");
  assert.equal(getBreathPhase(9, "4-6"), "EXHALE");
  assert.equal(getBreathPhase(10, "4-6"), "INHALE");

  assert.equal(getBreathPhase(2, "4-4-4-4"), "INHALE");
  assert.equal(getBreathPhase(6, "4-4-4-4"), "HOLD_IN");
  assert.equal(getBreathPhase(10, "4-4-4-4"), "EXHALE");
  assert.equal(getBreathPhase(14, "4-4-4-4"), "HOLD_OUT");
});

test("demo mode transitions through motion gating, stress, and emits Recovery Delta session", () => {
  const ctrl = createSimulator({
    deviceId: "asha-test",
    mode: "demo",
    sessionDurationSec: 5,
    jitter: () => 0,
  });

  const seenStates = new Set();
  let sessionResult = null;
  let exerciseHadHapticOff = false;

  for (let i = 0; i < 45; i++) {
    const { telemetry, session } = ctrl.step(1732920000 + i);
    seenStates.add(telemetry.stress_level);
    if (telemetry.stress_level === "ACTIVE_EXERCISE") {
      assert.equal(telemetry.motion_state, "MOVING");
      assert.equal(telemetry.haptic_active, false);
      exerciseHadHapticOff = true;
    }
    if (session) {
      sessionResult = session;
      break;
    }
  }

  assert.ok(seenStates.has("CALM"));
  assert.ok(seenStates.has("ACTIVE_EXERCISE"));
  assert.ok(seenStates.has("ELEVATED"));
  assert.ok(seenStates.has("HIGH_STRESS"));
  assert.ok(seenStates.has("HAPTIC_BREATHING"));
  assert.ok(exerciseHadHapticOff);
  assert.ok(sessionResult, "expected session result after haptic breathing finishes");
  assert.equal(sessionResult.device_id, "asha-test");
  assert.equal(sessionResult.trigger_type, "AUTO");
  assert.ok(sessionResult.recovery_delta_bpm < 0, "BPM should decrease after breathing session");
  assert.ok(sessionResult.recovery_delta_rmssd > 0, "RMSSD should increase after breathing session");
});

test("remote commands update config, clamp intensity, and trigger relaxation", () => {
  const ctrl = createSimulator({ mode: "interactive", sessionDurationSec: 5, jitter: () => 0 });
  const res = ctrl.applyCommand({
    action: "UPDATE_CONFIG",
    pwm_intensity: 140,
    breath_pattern: "4-4-4-4",
    trigger_relaxation: true,
    recalibrate_baseline: false,
  });

  assert.equal(res.pwmIntensity, 100);
  assert.equal(res.breathPattern, "4-4-4-4");
  assert.equal(res.state, "HAPTIC_BREATHING");

  const { telemetry } = ctrl.step(1732920100);
  assert.equal(telemetry.haptic_active, true);
  assert.equal(telemetry.breath_phase, "INHALE");
});
