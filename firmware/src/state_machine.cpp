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
  lastMotionMs_ = 0;
  lastSessionEndMs_ = 0;
  settling_ = false;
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
  // Sesi sebelumnya masih menunggu nilai "sesudah": tutup dulu pakai bacaan sekarang
  if (settling_) finalizePendingSession(sensor);
  state_ = STATE_HAPTIC_BREATHING;
  sessionStartMs_ = nowMs;
  activeTrigger_ = trigger;
  sessionBpmBefore_ = sensor.bpm;
  sessionRmssdBefore_ = sensor.rmssd;
  highStressSinceMs_ = 0;
  Serial.printf("[SM] Mulai sesi haptik (%s) BPM=%.1f RMSSD=%.1f\n",
                triggerTypeToStr(trigger), sessionBpmBefore_, sessionRmssdBefore_);
}

void AshaStateMachine::endHapticSession(uint32_t nowMs, const SensorReading& sensor, bool record) {
  lastSessionEndMs_ = nowMs;
  highStressSinceMs_ = 0;
  state_ = STATE_CALM;
  if (!record) {
    Serial.println("[SM] Sesi dihentikan < 10 s, tidak dicatat");
    return;
  }

  profile_.sessionCounter++;
  snprintf(pendingSession_.sessionId, sizeof(pendingSession_.sessionId),
           "sess-%03lu", static_cast<unsigned long>(profile_.sessionCounter));
  pendingSession_.triggerType = activeTrigger_;
  pendingSession_.durationSec = static_cast<uint16_t>((nowMs - sessionStartMs_) / 1000UL);
  pendingSession_.bpmBefore = sessionBpmBefore_;
  pendingSession_.rmssdBefore = sessionRmssdBefore_;
  saveProfileToNvs();

  // Bacaan saat ini diambil selagi motor bergetar di samping sensor -> simpan sebagai cadangan,
  // nilai "sesudah" yang dipakai diambil setelah motor diam POST_SESSION_SETTLE_MS.
  sessionBpmAtEnd_ = sensor.bpm;
  sessionRmssdAtEnd_ = sensor.rmssd;
  settling_ = true;
  settleUntilMs_ = nowMs + POST_SESSION_SETTLE_MS;
  Serial.printf("[SM] Sesi %s selesai, menunggu %lu s untuk nilai sesudah\n",
                pendingSession_.sessionId, static_cast<unsigned long>(POST_SESSION_SETTLE_MS / 1000UL));
}

void AshaStateMachine::finalizePendingSession(const SensorReading& sensor) {
  // Pakai bacaan setelah motor diam; kalau sensor sedang lepas, kembali ke bacaan saat sesi berakhir
  const bool fresh = sensor.ppgValid;
  pendingSession_.bpmAfter = fresh ? sensor.bpm : sessionBpmAtEnd_;
  pendingSession_.rmssdAfter = fresh ? sensor.rmssd : sessionRmssdAtEnd_;
  pendingSession_.recoveryDeltaBpm = pendingSession_.bpmAfter - pendingSession_.bpmBefore;
  pendingSession_.recoveryDeltaRmssd = pendingSession_.rmssdAfter - pendingSession_.rmssdBefore;
  settling_ = false;
  sessionReady_ = true;
  Serial.printf("[SM] Hasil %s%s: dBPM=%.1f dRMSSD=%.1f\n",
                pendingSession_.sessionId, fresh ? "" : " (cadangan)",
                pendingSession_.recoveryDeltaBpm, pendingSession_.recoveryDeltaRmssd);
}

void AshaStateMachine::adaptThresholdTowards(const SensorReading& sensor) {
  // Belajar hanya dari bacaan valid saat diam, dan hanya bila bacaan memang di atas kondisi normal
  // (BPM > baseline / RMSSD < baseline). Ambang hanya digeser ke arah lebih peka, 20% per tekan,
  // dan tidak pernah melewati baseline, supaya tekan tombol saat tenang tidak merusak ambang.
  if (!sensor.ppgValid || sensor.accelMag >= MOTION_GATING_THRESHOLD_G) return;
  bool changed = false;

  if (sensor.bpm > profile_.baselineBpm && sensor.bpm < profile_.thresholdBpm) {
    const float floorBpm = profile_.baselineBpm + ADAPTIVE_MIN_BPM_ABOVE_BASE;
    float next = profile_.thresholdBpm - ADAPTIVE_THRESHOLD_STEP * (profile_.thresholdBpm - sensor.bpm);
    next = max(next, floorBpm);
    if (next < profile_.thresholdBpm) {
      profile_.thresholdBpm = next;
      changed = true;
    }
  }

  if (sensor.rmssd < profile_.baselineRmssd && sensor.rmssd > profile_.thresholdRmssd) {
    const float capRmssd = min(profile_.baselineRmssd * 0.95f, THRESHOLD_RMSSD_MAX);
    float next = profile_.thresholdRmssd + ADAPTIVE_THRESHOLD_STEP * (sensor.rmssd - profile_.thresholdRmssd);
    next = min(next, capRmssd);
    if (next > profile_.thresholdRmssd) {
      profile_.thresholdRmssd = next;
      changed = true;
    }
  }

  if (changed) {
    saveProfileToNvs();
    Serial.printf("[SM] Adaptive threshold updated: BPM=%.1f RMSSD=%.1f\n",
                  profile_.thresholdBpm, profile_.thresholdRmssd);
  }
}

void AshaStateMachine::onLongButtonPress(uint32_t nowMs) {
  startCalibration(nowMs);
}

void AshaStateMachine::onShortButtonPress(uint32_t nowMs, const SensorReading& sensor) {
  if (state_ == STATE_HAPTIC_BREATHING) {
    // Tekan singkat saat sesi berjalan -> hentikan manual; dicatat jika sudah >= 10 s
    endHapticSession(nowMs, sensor, (nowMs - sessionStartMs_) / 1000UL >= 10);
    return;
  }

  adaptThresholdTowards(sensor);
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
  if (settling_ && static_cast<int32_t>(nowMs - settleUntilMs_) >= 0) {
    finalizePendingSession(sensor);
  }

  motionState_ = (sensor.accelMag >= MOTION_GATING_THRESHOLD_G) ? MOTION_MOVING : MOTION_STILL;
  // Getaran motor sendiri bisa terbaca MPU, jadi gerak selama sesi haptik tidak dihitung
  if (motionState_ == MOTION_MOVING && state_ != STATE_HAPTIC_BREATHING) {
    lastMotionMs_ = nowMs;
  }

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
      endHapticSession(nowMs, sensor, true);
    }
    return;
  }

  // Motion Gating: aktivitas fisik menahan deteksi stres & intervensi haptik
  if (motionState_ == MOTION_MOVING) {
    state_ = STATE_ACTIVE_EXERCISE;
    highStressSinceMs_ = 0;
    return;
  }

  // Masa pemulihan: HR masih tinggi & HRV masih rendah beberapa menit setelah bergerak,
  // jadi deteksi stres ditahan dan status tetap ACTIVE_EXERCISE (bukan HIGH_STRESS).
  if (lastMotionMs_ != 0 && nowMs - lastMotionMs_ < POST_EXERCISE_HOLDOFF_MS) {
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
  const bool autoCooldownOver =
      lastSessionEndMs_ == 0 || (nowMs - lastSessionEndMs_ >= AUTO_SESSION_COOLDOWN_MS);

  if (highStressNow) {
    state_ = STATE_HIGH_STRESS;
    if (highStressSinceMs_ == 0) {
      highStressSinceMs_ = nowMs;
    } else if (nowMs - highStressSinceMs_ >= STRESS_SUSTAIN_MS && autoCooldownOver) {
      // Saat masa jeda, status tetap HIGH_STRESS (dashboard bisa eskalasi) tapi motor belum diulang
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
