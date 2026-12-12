#include "state_machine.h"
#include <Preferences.h>
#include <stdio.h>
#include "config.h"

static Preferences prefs;

void AshaStateMachine::begin() {
  loadFromNvs();
  state_ = STATE_CALM;
  motionState_ = MOTION_STILL;
  highStressSinceMs_ = 0;
  sessionReady_ = false;
}

void AshaStateMachine::loadFromNvs() {
  prefs.begin("asha", true);
  profile_.baselineBpm    = prefs.getFloat("base_bpm", DEFAULT_BASELINE_BPM);
  profile_.baselineRmssd  = prefs.getFloat("base_hrv", DEFAULT_BASELINE_RMSSD);
  profile_.thresholdBpm   = prefs.getFloat("thr_bpm", DEFAULT_THRESHOLD_BPM);
  profile_.thresholdRmssd =
      constrain(prefs.getFloat("thr_hrv", DEFAULT_THRESHOLD_RMSSD), THRESHOLD_RMSSD_MIN, THRESHOLD_RMSSD_MAX);
  profile_.sessionCounter = prefs.getUInt("sess_cnt", 0);

  settings_.pwmIntensity       = prefs.getUChar("pwm", DEFAULT_PWM_INTENSITY);
  settings_.breathPattern      = static_cast<BreathPattern>(prefs.getUChar("pat", PATTERN_4_6));
  settings_.sessionDurationSec = prefs.getUShort("dur_s", DEFAULT_SESSION_SEC);
  prefs.end();

  if (settings_.pwmIntensity > 100) settings_.pwmIntensity = DEFAULT_PWM_INTENSITY;
  if (settings_.sessionDurationSec < 15 || settings_.sessionDurationSec > 300) {
    settings_.sessionDurationSec = DEFAULT_SESSION_SEC;
  }
}

void AshaStateMachine::saveProfileToNvs() {
  prefs.begin("asha", false);
  prefs.putFloat("base_bpm", profile_.baselineBpm);
  prefs.putFloat("base_hrv", profile_.baselineRmssd);
  prefs.putFloat("thr_bpm", profile_.thresholdBpm);
  prefs.putFloat("thr_hrv", profile_.thresholdRmssd);
  prefs.putUInt("sess_cnt", profile_.sessionCounter);
  prefs.end();
}

void AshaStateMachine::saveSettingsToNvs() {
  prefs.begin("asha", false);
  prefs.putUChar("pwm", settings_.pwmIntensity);
  prefs.putUChar("pat", static_cast<uint8_t>(settings_.breathPattern));
  prefs.putUShort("dur_s", settings_.sessionDurationSec);
  prefs.end();
}

void AshaStateMachine::startCalibration(uint32_t nowMs) {
  state_ = STATE_CALIBRATING;
  calibrationStartMs_ = nowMs;
  lastCalSampleMs_ = 0;
  calBpmSum_ = 0.0f;
  calRmssdSum_ = 0.0f;
  calSamples_ = 0;
  highStressSinceMs_ = 0;
  Serial.println("[SM] Kalibrasi baseline 30 detik dimulai...");
}

void AshaStateMachine::startHapticSession(
    uint32_t nowMs, TriggerType trigger, const SensorReading& sensor) {
  state_ = STATE_HAPTIC_BREATHING;
  sessionStartMs_ = nowMs;
  activeTrigger_ = trigger;
  sessionBpmBefore_ = sensor.bpm;
  sessionRmssdBefore_ = sensor.rmssd;
  highStressSinceMs_ = 0;
  Serial.printf("[SM] Mulai sesi haptik (%s) BPM=%.1f RMSSD=%.1f\n",
                triggerTypeToStr(trigger), sessionBpmBefore_, sessionRmssdBefore_);
}

void AshaStateMachine::onLongButtonPress(uint32_t nowMs) {
  startCalibration(nowMs);
}

void AshaStateMachine::onShortButtonPress(uint32_t nowMs, const SensorReading& sensor) {
  if (state_ == STATE_HAPTIC_BREATHING) {
    // Tekan singkat saat sesi berjalan -> hentikan manual dan tetap catat jika sudah > 10s
    uint32_t elapsedSec = (nowMs - sessionStartMs_) / 1000;
    if (elapsedSec >= 10) {
      profile_.sessionCounter++;
      snprintf(pendingSession_.sessionId, sizeof(pendingSession_.sessionId),
               "sess-%03lu", static_cast<unsigned long>(profile_.sessionCounter));
      pendingSession_.triggerType = activeTrigger_;
      pendingSession_.durationSec = static_cast<uint16_t>(elapsedSec);
      pendingSession_.bpmBefore = sessionBpmBefore_;
      pendingSession_.bpmAfter = sensor.bpm;
      pendingSession_.rmssdBefore = sessionRmssdBefore_;
      pendingSession_.rmssdAfter = sensor.rmssd;
      pendingSession_.recoveryDeltaBpm = sensor.bpm - sessionBpmBefore_;
      pendingSession_.recoveryDeltaRmssd = sensor.rmssd - sessionRmssdBefore_;
      sessionReady_ = true;
      saveProfileToNvs();
    }
    state_ = STATE_CALM;
    return;
  }

  // Adaptive learning: geser ambang batas personal menuju pembacaan saat user merasa cemas
  if (sensor.ppgValid && sensor.accelMag < MOTION_GATING_THRESHOLD_G) {
    profile_.thresholdBpm = constrain((profile_.thresholdBpm + sensor.bpm) * 0.5f, 70.0f, 130.0f);
    profile_.thresholdRmssd =
        constrain((profile_.thresholdRmssd + sensor.rmssd) * 0.5f, THRESHOLD_RMSSD_MIN, THRESHOLD_RMSSD_MAX);
    saveProfileToNvs();
    Serial.printf("[SM] Adaptive threshold updated: BPM=%.1f RMSSD=%.1f\n",
                  profile_.thresholdBpm, profile_.thresholdRmssd);
  }

  startHapticSession(nowMs, TRIGGER_MANUAL, sensor);
}

void AshaStateMachine::applyRemoteCommand(
    uint32_t nowMs,
    const SensorReading& sensor,
    bool hasPwm,
    int pwmIntensity,
    bool hasPattern,
    BreathPattern pattern,
    bool triggerRelaxation,
    bool recalibrateBaseline) {
  bool settingsChanged = false;
  if (hasPwm) {
    settings_.pwmIntensity = static_cast<uint8_t>(constrain(pwmIntensity, 0, 100));
    settingsChanged = true;
  }
  if (hasPattern) {
    settings_.breathPattern = pattern;
    settingsChanged = true;
  }
  if (settingsChanged) saveSettingsToNvs();

  if (recalibrateBaseline) {
    startCalibration(nowMs);
  } else if (triggerRelaxation) {
    startHapticSession(nowMs, TRIGGER_REMOTE, sensor);
  }
}

uint16_t AshaStateMachine::calibrationRemainingSec(uint32_t nowMs) const {
  if (state_ != STATE_CALIBRATING) return 0;
  uint32_t elapsed = nowMs - calibrationStartMs_;
  if (elapsed >= CALIBRATION_DURATION_MS) return 0;
  return static_cast<uint16_t>((CALIBRATION_DURATION_MS - elapsed + 999) / 1000);
}

SessionResult AshaStateMachine::consumeSession() {
  sessionReady_ = false;
  return pendingSession_;
}

void AshaStateMachine::update(uint32_t nowMs, const SensorReading& sensor) {
  motionState_ = (sensor.accelMag >= MOTION_GATING_THRESHOLD_G) ? MOTION_MOVING : MOTION_STILL;

  if (state_ == STATE_CALIBRATING) {
    if (sensor.ppgValid && motionState_ == MOTION_STILL &&
        (lastCalSampleMs_ == 0 || (nowMs - lastCalSampleMs_ >= CAL_SAMPLE_INTERVAL_MS))) {
      lastCalSampleMs_ = nowMs;
      calBpmSum_ += sensor.bpm;
      calRmssdSum_ += sensor.rmssd;
      calSamples_++;
    }
    if (nowMs - calibrationStartMs_ >= CALIBRATION_DURATION_MS) {
      if (calSamples_ > 0) {
        profile_.baselineBpm = calBpmSum_ / static_cast<float>(calSamples_);
        profile_.baselineRmssd = calRmssdSum_ / static_cast<float>(calSamples_);
        profile_.thresholdBpm = constrain(profile_.baselineBpm + 12.0f, 72.0f, 130.0f);
        profile_.thresholdRmssd =
            constrain(profile_.baselineRmssd * 0.72f, THRESHOLD_RMSSD_MIN, THRESHOLD_RMSSD_MAX);
        saveProfileToNvs();
        Serial.printf("[SM] Kalibrasi selesai! Base BPM=%.1f HRV=%.1f -> Thr BPM=%.1f HRV=%.1f\n",
                      profile_.baselineBpm, profile_.baselineRmssd,
                      profile_.thresholdBpm, profile_.thresholdRmssd);
      } else {
        Serial.println("[SM] Kalibrasi selesai tanpa sampel valid; memakai profil sebelumnya.");
      }
      state_ = STATE_CALM;
    }
    return;
  }

  if (state_ == STATE_HAPTIC_BREATHING) {
    uint32_t durationMs = static_cast<uint32_t>(settings_.sessionDurationSec) * 1000UL;
    if (nowMs - sessionStartMs_ >= durationMs) {
      profile_.sessionCounter++;
      snprintf(pendingSession_.sessionId, sizeof(pendingSession_.sessionId),
               "sess-%03lu", static_cast<unsigned long>(profile_.sessionCounter));
      pendingSession_.triggerType = activeTrigger_;
      pendingSession_.durationSec = settings_.sessionDurationSec;
      pendingSession_.bpmBefore = sessionBpmBefore_;
      pendingSession_.bpmAfter = sensor.bpm;
      pendingSession_.rmssdBefore = sessionRmssdBefore_;
      pendingSession_.rmssdAfter = sensor.rmssd;
      pendingSession_.recoveryDeltaBpm = sensor.bpm - sessionBpmBefore_;
      pendingSession_.recoveryDeltaRmssd = sensor.rmssd - sessionRmssdBefore_;
      sessionReady_ = true;
      saveProfileToNvs();
      Serial.printf("[SM] Sesi selesai (%s): ΔBPM=%.1f ΔRMSSD=%.1f\n",
                    pendingSession_.sessionId,
                    pendingSession_.recoveryDeltaBpm,
                    pendingSession_.recoveryDeltaRmssd);
      state_ = STATE_CALM;
    }
    return;
  }

  // Motion Gating: aktivitas fisik menahan deteksi stres & intervensi haptik
  if (motionState_ == MOTION_MOVING) {
    state_ = STATE_ACTIVE_EXERCISE;
    highStressSinceMs_ = 0;
    return;
  }

  if (!sensor.ppgValid) {
    state_ = STATE_CALM;
    highStressSinceMs_ = 0;
    return;
  }

  const bool highStressNow =
      (sensor.bpm >= profile_.thresholdBpm) && (sensor.rmssd <= profile_.thresholdRmssd);
  const bool elevatedNow =
      (sensor.bpm >= profile_.thresholdBpm - 5.0f) || (sensor.rmssd <= profile_.thresholdRmssd + 4.0f);

  if (highStressNow) {
    state_ = STATE_HIGH_STRESS;
    if (highStressSinceMs_ == 0) {
      highStressSinceMs_ = nowMs;
    } else if (nowMs - highStressSinceMs_ >= STRESS_SUSTAIN_MS) {
      startHapticSession(nowMs, TRIGGER_AUTO, sensor);
    }
  } else if (elevatedNow) {
    state_ = STATE_ELEVATED;
    highStressSinceMs_ = 0;
  } else {
    state_ = STATE_CALM;
    highStressSinceMs_ = 0;
  }
}
