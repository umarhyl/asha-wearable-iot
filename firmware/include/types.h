#pragma once

#include <stdint.h>

enum SystemState : uint8_t {
  STATE_CALIBRATING = 0,
  STATE_CALM,
  STATE_ACTIVE_EXERCISE,
  STATE_ELEVATED,
  STATE_HIGH_STRESS,
  STATE_HAPTIC_BREATHING
};

enum MotionState : uint8_t {
  MOTION_STILL = 0,
  MOTION_MOVING
};

enum BreathPhase : uint8_t {
  BREATH_NONE = 0,
  BREATH_INHALE,
  BREATH_HOLD_IN,
  BREATH_EXHALE,
  BREATH_HOLD_OUT
};

enum BreathPattern : uint8_t {
  PATTERN_4_6 = 0,
  PATTERN_4_4_4_4
};

enum TriggerType : uint8_t {
  TRIGGER_AUTO = 0,
  TRIGGER_MANUAL,
  TRIGGER_REMOTE
};

struct SensorReading {
  float bpm;
  float rmssd;
  float accelMag;
  bool ppgValid;
  bool mpuOk;
  bool maxOk;
  bool fingerDetected;
  uint32_t lastBeatMs;
  float signalQuality = 0.0f;  // 0..1, keteraturan denyut (autokorelasi 8 s); rendah = noise/kontak buruk
};

struct PersonalProfile {
  float baselineBpm;
  float baselineRmssd;
  float thresholdBpm;
  float thresholdRmssd;
  uint32_t sessionCounter;
};

struct DeviceSettings {
  uint8_t pwmIntensity;
  BreathPattern breathPattern;
  uint16_t sessionDurationSec;
};

struct SessionResult {
  char sessionId[24];
  TriggerType triggerType;
  uint16_t durationSec;
  float bpmBefore;
  float bpmAfter;
  float rmssdBefore;
  float rmssdAfter;
  float recoveryDeltaBpm;
  float recoveryDeltaRmssd;
};

inline const char* systemStateToStr(SystemState state) {
  switch (state) {
    case STATE_CALIBRATING:      return "CALIBRATING";
    case STATE_CALM:             return "CALM";
    case STATE_ACTIVE_EXERCISE:  return "ACTIVE_EXERCISE";
    case STATE_ELEVATED:         return "ELEVATED";
    case STATE_HIGH_STRESS:      return "HIGH_STRESS";
    case STATE_HAPTIC_BREATHING: return "HAPTIC_BREATHING";
    default:                     return "CALM";
  }
}

inline const char* systemStateShort(SystemState state) {
  switch (state) {
    case STATE_CALIBRATING:      return "CALB";
    case STATE_CALM:             return "CALM";
    case STATE_ACTIVE_EXERCISE:  return "ACTV";
    case STATE_ELEVATED:         return "ELEV";
    case STATE_HIGH_STRESS:      return "STRS";
    case STATE_HAPTIC_BREATHING: return "HAPT";
    default:                     return "CALM";
  }
}

inline const char* motionStateToStr(MotionState state) {
  return state == MOTION_MOVING ? "MOVING" : "STILL";
}

inline const char* breathPhaseToStr(BreathPhase phase) {
  switch (phase) {
    case BREATH_INHALE:   return "INHALE";
    case BREATH_HOLD_IN:  return "HOLD_IN";
    case BREATH_EXHALE:   return "EXHALE";
    case BREATH_HOLD_OUT: return "HOLD_OUT";
    default:              return "NONE";
  }
}

inline const char* breathPhaseShort(BreathPhase phase) {
  switch (phase) {
    case BREATH_INHALE:   return "IN";
    case BREATH_HOLD_IN:  return "HLD";
    case BREATH_EXHALE:   return "OUT";
    case BREATH_HOLD_OUT: return "RST";
    default:              return "--";
  }
}

inline const char* triggerTypeToStr(TriggerType type) {
  switch (type) {
    case TRIGGER_MANUAL: return "MANUAL";
    case TRIGGER_REMOTE: return "REMOTE";
    default:             return "AUTO";
  }
}
