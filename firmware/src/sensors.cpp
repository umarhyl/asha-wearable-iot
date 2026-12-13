#include "sensors.h"
#include <Wire.h>
#include <algorithm>
#include <math.h>
#include "config.h"

#include <MAX30105.h>
static MAX30105 particleSensor;

// Counter debug (kumulatif sejak boot) supaya kelihatan apakah puncak/IBI
// benar-benar terdeteksi atau malah terus ditolak.
static uint32_t dbgPeakCount_ = 0;
static uint32_t dbgPeakTooSoon_ = 0;
static uint32_t dbgIbiAccepted_ = 0;
static uint32_t dbgIbiRejected_ = 0;
static uint32_t dbgNoSkinSamples_ = 0;
static uint32_t dbgLastRawIr_ = 0;
static float dbgLastAc_ = 0.0f;
static float dbgLastSmoothAc_ = 0.0f;
static float dbgLastThreshold_ = 0.0f;
static float dbgLastIbiMs_ = 0.0f;

void SensorManager::begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  initMax30102();
  initMpu6050();
}

void SensorManager::initMax30102() {
  bool ok = false;
  for (uint8_t attempt = 0; attempt < 3 && !ok; attempt++) {
    ok = particleSensor.begin(Wire, I2C_SPEED_FAST, I2C_ADDR_MAX30102);
    if (!ok) delay(100);
  }
  if (!ok) {
    Serial.println("[SENS] MAX30102 tidak terdeteksi di 0x57 setelah 3 percobaan!");
    reading_.maxOk = false;
    return;
  }
  // 400 Hz internal / 4x FIFO avg = 100 Hz efektif; 411us (18-bit) + 16384 nA + IR 0x50 agar nadi jari & pergelangan terbaca tanpa saturasi
  particleSensor.setup(0x50, 4, 2, 400, 411, 16384);
  // Red LED cukup redup (indikator hidup); ekstraksi BPM/HRV hanya memakai kanal IR
  particleSensor.setPulseAmplitudeRed(0x04);
  particleSensor.setPulseAmplitudeIR(0x50);
  reading_.maxOk = true;
  Serial.println("[SENS] MAX30102 siap (0x57)");
}

void SensorManager::initMpu6050() {
  Wire.beginTransmission(I2C_ADDR_MPU6050);
  Wire.write(0x6B);  // PWR_MGMT_1
  Wire.write(0x00);  // Wake up MPU6050
  if (Wire.endTransmission() != 0) {
    Serial.println("[SENS] MPU6050 tidak terdeteksi di 0x68!");
    reading_.mpuOk = false;
    return;
  }

  Wire.beginTransmission(I2C_ADDR_MPU6050);
  Wire.write(0x1C);  // ACCEL_CONFIG: +/- 2g (16384 LSB/g)
  Wire.write(0x00);
  Wire.endTransmission();

  reading_.mpuOk = true;
  Serial.println("[SENS] MPU6050 siap (0x68)");
}

void SensorManager::updateMpu6050() {
  if (!reading_.mpuOk) return;
  Wire.beginTransmission(I2C_ADDR_MPU6050);
  Wire.write(0x3B);  // ACCEL_XOUT_H
  if (Wire.endTransmission(false) != 0) return;

  if (Wire.requestFrom(I2C_ADDR_MPU6050, static_cast<uint8_t>(6)) != 6) return;
  int16_t rawX = (Wire.read() << 8) | Wire.read();
  int16_t rawY = (Wire.read() << 8) | Wire.read();
  int16_t rawZ = (Wire.read() << 8) | Wire.read();

  float ax = static_cast<float>(rawX) / 16384.0f;
  float ay = static_cast<float>(rawY) / 16384.0f;
  float az = static_cast<float>(rawZ) / 16384.0f;

  // Hilangkan komponen gravitasi 1.0g agar akselerasi dinamis tangan terukur bersih
  float mag = sqrtf(ax * ax + ay * ay + az * az);
  float dyn = fabsf(mag - 1.0f);
  reading_.accelMag = 0.80f * reading_.accelMag + 0.20f * dyn;
}

void SensorManager::recordIbi(float ibiMs) {
  if (ibiCount_ >= 4) {
    // Bandingkan dengan median buffer, bukan IBI sebelumnya. Satu detak palsu
    // tidak boleh menggeser acuan untuk detak-detak berikutnya.
    float sorted[IBI_BUF_SIZE];
    for (uint8_t i = 0; i < ibiCount_; i++) sorted[i] = ibiBuf_[i];
    std::sort(sorted, sorted + ibiCount_);
    float median = (ibiCount_ & 1)
                       ? sorted[ibiCount_ / 2]
                       : 0.5f * (sorted[ibiCount_ / 2 - 1] + sorted[ibiCount_ / 2]);

    if (fabsf(ibiMs - median) > median * IBI_ARTIFACT_DIFF_RATIO) {
      ibiRejectStreak_++;
      dbgIbiRejected_++;
      if (ibiRejectStreak_ < 3) {
        return;  // Tolak artefak/ektopik tunggal (>25% dari median)
      }
      // Jika 3 detak berturut-turut bergeser, terima sebagai perubahan ritme nyata
      ibiCount_ = 0;
      ibiHead_ = 0;
    }
  }
  ibiRejectStreak_ = 0;
  dbgIbiAccepted_++;
  dbgLastIbiMs_ = ibiMs;
  ibiBuf_[ibiHead_] = ibiMs;
  ibiHead_ = (ibiHead_ + 1) % IBI_BUF_SIZE;
  if (ibiCount_ < IBI_BUF_SIZE) ibiCount_++;
  recomputeHrv();
}

void SensorManager::recomputeHrv() {
  if (ibiCount_ < 4) return;
  float sumIbi = 0.0f;
  for (uint8_t i = 0; i < ibiCount_; i++) {
    sumIbi += ibiBuf_[i];
  }
  float meanIbi = sumIbi / static_cast<float>(ibiCount_);
  float bpm = 60000.0f / meanIbi;

  // Hitung RMSSD berurutan dari buffer melingkar (tertua -> terbaru)
  uint8_t start = (ibiCount_ == IBI_BUF_SIZE) ? ibiHead_ : 0;
  float sumSqDiff = 0.0f;
  for (uint8_t i = 1; i < ibiCount_; i++) {
    uint8_t idxPrev = (start + i - 1) % IBI_BUF_SIZE;
    uint8_t idxCurr = (start + i) % IBI_BUF_SIZE;
    float d = ibiBuf_[idxCurr] - ibiBuf_[idxPrev];
    sumSqDiff += d * d;
  }
  float rmssd = sqrtf(sumSqDiff / static_cast<float>(ibiCount_ - 1));

  reading_.bpm = constrain(bpm, 40.0f, 190.0f);
  reading_.rmssd = constrain(rmssd, 5.0f, 150.0f);
  reading_.ppgValid = true;
}

void SensorManager::updateMax30102(uint32_t nowMs) {
  if (!reading_.maxOk) return;
  particleSensor.check();

  while (particleSensor.available()) {
    uint32_t ir = particleSensor.getFIFOIR();
    particleSensor.nextSample();
    sampleIndex_++;
    dbgLastRawIr_ = ir;

    if (ir < PPG_FINGER_IR_THRESHOLD) {
      dbgNoSkinSamples_++;
      reading_.ppgValid = false;
      reading_.fingerDetected = false;
      dcFilter_ = static_cast<float>(ir);
      envelope_ = 15.0f;
      ibiCount_ = 0;
      ibiRejectStreak_ = 0;
      lastBeatSampleMs_ = 0.0;
      continue;
    }
    reading_.fingerDetected = true;

    if (dcFilter_ < 1.0f) dcFilter_ = static_cast<float>(ir);
    dcFilter_ = 0.95f * dcFilter_ + 0.05f * static_cast<float>(ir);
    // Inversi sinyal IR karena volume darah puncak menyerap lebih banyak cahaya IR
    float ac = dcFilter_ - static_cast<float>(ir);

    maBuf_[maIdx_] = ac;
    maIdx_ = (maIdx_ + 1) % MA_SIZE;
    float smoothAc = 0.0f;
    for (uint8_t i = 0; i < MA_SIZE; i++) smoothAc += maBuf_[i];
    smoothAc /= static_cast<float>(MA_SIZE);
    dbgLastAc_ = ac;
    dbgLastSmoothAc_ = smoothAc;

    if (PPG_RAW_DUMP && sampleIndex_ <= 500) {
      Serial.printf("RAW,%lu,%lu,%d\n", static_cast<unsigned long>(sampleIndex_),
                    static_cast<unsigned long>(ir), static_cast<int>(smoothAc));
    }

    if (smoothAc > envelope_) envelope_ = smoothAc;
    else envelope_ *= 0.992f;
    float threshold = max(8.0f, envelope_ * PPG_PEAK_THRESHOLD_RATIO);
    dbgLastThreshold_ = threshold;

    // Deteksi puncak lokal + interpolasi parabolik sub-sampel (Mejia-Mejia et al., 2020)
    if (prevAc_ > prevPrevAc_ && prevAc_ >= smoothAc && prevAc_ > threshold) {
      float denom = prevPrevAc_ - 2.0f * prevAc_ + smoothAc;
      float frac = (fabsf(denom) > 1e-3f)
                       ? constrain(0.5f * (prevPrevAc_ - smoothAc) / denom, -0.5f, 0.5f)
                       : 0.0f;
      double peakSampleMs =
          (static_cast<double>(sampleIndex_ - 1) + static_cast<double>(frac)) *
          static_cast<double>(PPG_FIFO_PERIOD_MS);

      // Tolak puncak kedua (dicrotic notch / noise) yang datang terlalu dekat.
      const bool tooSoon =
          lastBeatSampleMs_ > 0.0 &&
          (peakSampleMs - lastBeatSampleMs_) < static_cast<double>(PPG_MIN_PEAK_DISTANCE_MS);

      if (tooSoon) {
        dbgPeakTooSoon_++;
      } else {
        dbgPeakCount_++;
        if (lastBeatSampleMs_ > 0.0) {
          double ibi = peakSampleMs - lastBeatSampleMs_;
          if (ibi >= 330.0 && ibi <= 1500.0) {
            recordIbi(static_cast<float>(ibi));
            lastBeatSampleMs_ = peakSampleMs;
            lastBeatMs_ = nowMs;
            reading_.lastBeatMs = nowMs;
          } else if (ibi > 1500.0) {
            lastBeatSampleMs_ = peakSampleMs;
            lastBeatMs_ = nowMs;
            reading_.lastBeatMs = nowMs;
          }
        } else {
          lastBeatSampleMs_ = peakSampleMs;
          lastBeatMs_ = nowMs;
          reading_.lastBeatMs = nowMs;
        }
      }
    }

    prevPrevAc_ = prevAc_;
    prevAc_ = smoothAc;
  }

  if (lastBeatMs_ > 0 && (nowMs - lastBeatMs_ > 3500)) {
    reading_.ppgValid = false;
  }

  if (PPG_DEBUG_SERIAL) {
    static uint32_t lastDebugMs = 0;
    if (nowMs - lastDebugMs >= 500) {
      lastDebugMs = nowMs;
      Serial.printf(
          "[PPG-DBG] raw=%lu dc=%.0f ac=%.1f sm=%.1f env=%.1f thr=%.1f "
          "peaks=%lu early=%lu ok=%lu rej=%lu lastIbi=%.0f noskin=%lu "
          "cnt=%u valid=%d bpm=%.1f rmssd=%.1f accel=%.2f\n",
          static_cast<unsigned long>(dbgLastRawIr_), dcFilter_, dbgLastAc_,
          dbgLastSmoothAc_, envelope_, dbgLastThreshold_,
          static_cast<unsigned long>(dbgPeakCount_),
          static_cast<unsigned long>(dbgPeakTooSoon_),
          static_cast<unsigned long>(dbgIbiAccepted_),
          static_cast<unsigned long>(dbgIbiRejected_), dbgLastIbiMs_,
          static_cast<unsigned long>(dbgNoSkinSamples_), ibiCount_,
          reading_.ppgValid ? 1 : 0, reading_.bpm, reading_.rmssd,
          reading_.accelMag);
    }
  }
}

void SensorManager::update(uint32_t nowMs, SystemState currentState) {
  (void)currentState;
  updateMax30102(nowMs);
  if (nowMs - lastMpuMs_ >= MPU_SAMPLE_INTERVAL_MS) {
    lastMpuMs_ = nowMs;
    updateMpu6050();
  }
}
