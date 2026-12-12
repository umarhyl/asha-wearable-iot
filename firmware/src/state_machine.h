#pragma once

#include <Arduino.h>
#include "types.h"

class AshaStateMachine {
 public:
  void begin();
  void update(uint32_t nowMs, const SensorReading& sensor);

  void onShortButtonPress(uint32_t nowMs, const SensorReading& sensor);
  void onLongButtonPress(uint32_t nowMs);
  void applyRemoteCommand(
      uint32_t nowMs,
      const SensorReading& sensor,
      bool hasPwm,
      int pwmIntensity,
      bool hasPattern,
      BreathPattern pattern,
      bool triggerRelaxation,
      bool recalibrateBaseline);

  SystemState state() const { return state_; }
  MotionState motionState() const { return motionState_; }
  const PersonalProfile& profile() const { return profile_; }
  const DeviceSettings& settings() const { return settings_; }

  bool isHapticActive() const { return state_ == STATE_HAPTIC_BREATHING; }
  uint32_t hapticElapsedMs(uint32_t nowMs) const {
    return isHapticActive() ? (nowMs - sessionStartMs_) : 0;
  }
  uint16_t calibrationRemainingSec(uint32_t nowMs) const;

  bool hasPendingSession() const { return sessionReady_; }
  SessionResult consumeSession();

 private:
  void loadFromNvs();
  void saveProfileToNvs();
  void saveSettingsToNvs();
  void startCalibration(uint32_t nowMs);
  void startHapticSession(uint32_t nowMs, TriggerType trigger, const SensorReading& sensor);
  void endHapticSession(uint32_t nowMs, const SensorReading& sensor, bool record);
  void finalizePendingSession(const SensorReading& sensor);
  void adaptThresholdTowards(const SensorReading& sensor);

  SystemState state_ = STATE_CALM;
  MotionState motionState_ = MOTION_STILL;
  PersonalProfile profile_{};
  DeviceSettings settings_{};

  uint32_t calibrationStartMs_ = 0;
  uint32_t lastCalSampleMs_ = 0;
  float calBpmSum_ = 0.0f;
  float calRmssdSum_ = 0.0f;
  uint32_t calSamples_ = 0;

  uint32_t highStressSinceMs_ = 0;

  uint32_t sessionStartMs_ = 0;
  TriggerType activeTrigger_ = TRIGGER_AUTO;
  float sessionBpmBefore_ = 0.0f;
  float sessionRmssdBefore_ = 0.0f;
  bool sessionReady_ = false;
  SessionResult pendingSession_{};

  uint32_t lastMotionMs_ = 0;      // terakhir kali tangan terdeteksi bergerak (0 = belum pernah)
  uint32_t lastSessionEndMs_ = 0;  // akhir sesi haptik terakhir (0 = belum pernah)

  // Sesi yang sudah selesai tapi menunggu POST_SESSION_SETTLE_MS agar nilai "sesudah" bebas getaran motor
  bool settling_ = false;
  uint32_t settleUntilMs_ = 0;
  float sessionBpmAtEnd_ = 0.0f;
  float sessionRmssdAtEnd_ = 0.0f;
};
