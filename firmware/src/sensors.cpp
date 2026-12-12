#include "sensors.h"
#include <Wire.h>
#include <math.h>
#include "config.h"

#include <MAX30105.h>
static MAX30105 particleSensor;

void SensorManager::begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  initMax30102();
  initMpu6050();
}

void SensorManager::initMax30102() {
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST, I2C_ADDR_MAX30102)) {
    Serial.println("[SENS] MAX30102 tidak terdeteksi di 0x57!");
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
  if (ibiCount_ >= 3) {
    uint8_t prevIdx = (ibiHead_ + IBI_BUF_SIZE - 1) % IBI_BUF_SIZE;
    float prevIbi = ibiBuf_[prevIdx];
    if (fabsf(ibiMs - prevIbi) > prevIbi * IBI_ARTIFACT_DIFF_RATIO) {
      ibiRejectStreak_++;
      if (ibiRejectStreak_ < 3) {
        return;  // Tolak artefak/ektopik tunggal (>25% dari IBI sebelumnya)
      }
      // Jika 3 detak berturut-turut bergeser, terima sebagai perubahan ritme nyata
      ibiCount_ = 0;
      ibiHead_ = 0;
    }
  }
  ibiRejectStreak_ = 0;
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

    if (ir < PPG_FINGER_IR_THRESHOLD) {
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
    maIdx_ = (maIdx_ + 1) & 0x03;
    float smoothAc = 0.25f * (maBuf_[0] + maBuf_[1] + maBuf_[2] + maBuf_[3]);

    if (smoothAc > envelope_) envelope_ = smoothAc;
    else envelope_ *= 0.992f;
    float threshold = max(8.0f, envelope_ * 0.40f);

    // Deteksi puncak lokal + interpolasi parabolik sub-sampel (Mejia-Mejia et al., 2020)
    if (prevAc_ > prevPrevAc_ && prevAc_ >= smoothAc && prevAc_ > threshold) {
      float denom = prevPrevAc_ - 2.0f * prevAc_ + smoothAc;
      float frac = (fabsf(denom) > 1e-3f)
                       ? constrain(0.5f * (prevPrevAc_ - smoothAc) / denom, -0.5f, 0.5f)
                       : 0.0f;
      double peakSampleMs =
          (static_cast<double>(sampleIndex_ - 1) + static_cast<double>(frac)) *
          static_cast<double>(PPG_FIFO_PERIOD_MS);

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

    prevPrevAc_ = prevAc_;
    prevAc_ = smoothAc;
  }

  if (lastBeatMs_ > 0 && (nowMs - lastBeatMs_ > 3500)) {
    reading_.ppgValid = false;
  }

  static uint32_t lastLogMs = 0;
  if (nowMs - lastLogMs >= 1000) {
    lastLogMs = nowMs;
    Serial.printf("[PPG] ir=%.0f env=%.1f ibiCnt=%u valid=%d bpm=%.1f\n",
                  dcFilter_, envelope_, ibiCount_, reading_.ppgValid ? 1 : 0, reading_.bpm);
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
