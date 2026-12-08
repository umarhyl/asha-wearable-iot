#include "sensors.h"
#include <Wire.h>
#include <math.h>
#include "config.h"

#ifndef MOCK_SENSORS
  #include <MAX30105.h>
  static MAX30105 particleSensor;
#endif

void SensorManager::begin() {
#ifdef MOCK_SENSORS
  reading_.bpm = DEFAULT_BASELINE_BPM;
  reading_.rmssd = DEFAULT_BASELINE_RMSSD;
  reading_.accelMag = 0.03f;
  reading_.ppgValid = true;
  reading_.mpuOk = true;
  reading_.maxOk = true;
  Serial.println("[SENS] MOCK_SENSORS mode aktif (ketik 0=auto 1=calm 2=exercise 3=elev 4=stress)");
#else
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  initMax30102();
  initMpu6050();
#endif
}

void SensorManager::initMax30102() {
#ifndef MOCK_SENSORS
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST, I2C_ADDR_MAX30102)) {
    Serial.println("[SENS] MAX30102 tidak terdeteksi di 0x57!");
    reading_.maxOk = false;
    return;
  }
  // 100 Hz sample rate, 4x avg, Red+IR mode, 411us pulse width, 4096 ADC range
  particleSensor.setup(0x28, 4, 2, 100, 411, 4096);
  particleSensor.setPulseAmplitudeRed(0x1F);
  particleSensor.setPulseAmplitudeIR(0x28);
  reading_.maxOk = true;
  Serial.println("[SENS] MAX30102 siap (0x57)");
#endif
}

void SensorManager::initMpu6050() {
#ifndef MOCK_SENSORS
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
#endif
}

void SensorManager::updateMpu6050() {
#ifndef MOCK_SENSORS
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
#endif
}

void SensorManager::recordIbi(uint32_t ibiMs) {
#ifndef MOCK_SENSORS
  if (ibiCount_ >= 3) {
    uint8_t prevIdx = (ibiHead_ + IBI_BUF_SIZE - 1) % IBI_BUF_SIZE;
    int32_t diff = static_cast<int32_t>(ibiMs) - static_cast<int32_t>(ibiBuf_[prevIdx]);
    if (abs(diff) > 260) {
      return;  // Tolak lonjakan artifak gerakan tunggal
    }
  }
  ibiBuf_[ibiHead_] = static_cast<uint16_t>(ibiMs);
  ibiHead_ = (ibiHead_ + 1) % IBI_BUF_SIZE;
  if (ibiCount_ < IBI_BUF_SIZE) ibiCount_++;
  recomputeHrv();
#else
  (void)ibiMs;
#endif
}

void SensorManager::recomputeHrv() {
#ifndef MOCK_SENSORS
  if (ibiCount_ < 4) return;
  float sumIbi = 0.0f;
  for (uint8_t i = 0; i < ibiCount_; i++) {
    sumIbi += static_cast<float>(ibiBuf_[i]);
  }
  float meanIbi = sumIbi / static_cast<float>(ibiCount_);
  float bpm = 60000.0f / meanIbi;

  // Hitung RMSSD berurutan dari buffer melingkar (tertua -> terbaru)
  uint8_t start = (ibiCount_ == IBI_BUF_SIZE) ? ibiHead_ : 0;
  float sumSqDiff = 0.0f;
  for (uint8_t i = 1; i < ibiCount_; i++) {
    uint8_t idxPrev = (start + i - 1) % IBI_BUF_SIZE;
    uint8_t idxCurr = (start + i) % IBI_BUF_SIZE;
    float d = static_cast<float>(ibiBuf_[idxCurr]) - static_cast<float>(ibiBuf_[idxPrev]);
    sumSqDiff += d * d;
  }
  float rmssd = sqrtf(sumSqDiff / static_cast<float>(ibiCount_ - 1));

  reading_.bpm = constrain(bpm, 40.0f, 190.0f);
  reading_.rmssd = constrain(rmssd, 5.0f, 150.0f);
  reading_.ppgValid = true;
#endif
}

void SensorManager::updateMax30102(uint32_t nowMs) {
#ifndef MOCK_SENSORS
  if (!reading_.maxOk) return;
  particleSensor.check();

  while (particleSensor.available()) {
    uint32_t ir = particleSensor.getFIFOIR();
    particleSensor.nextSample();

    if (ir < PPG_FINGER_IR_THRESHOLD) {
      reading_.ppgValid = false;
      dcFilter_ = static_cast<float>(ir);
      envelope_ = 50.0f;
      ibiCount_ = 0;
      continue;
    }

    if (dcFilter_ < 1.0f) dcFilter_ = static_cast<float>(ir);
    dcFilter_ = 0.95f * dcFilter_ + 0.05f * static_cast<float>(ir);
    // Inversi sinyal IR karena volume darah puncak menyerap lebih banyak cahaya IR
    float ac = dcFilter_ - static_cast<float>(ir);

    maBuf_[maIdx_] = ac;
    maIdx_ = (maIdx_ + 1) & 0x03;
    float smoothAc = 0.25f * (maBuf_[0] + maBuf_[1] + maBuf_[2] + maBuf_[3]);

    if (smoothAc > envelope_) envelope_ = smoothAc;
    else envelope_ *= 0.992f;
    float threshold = max(25.0f, envelope_ * 0.45f);

    // Deteksi puncak lokal dengan periode refrakter 330 ms (maks ~180 BPM)
    if (prevAc_ > prevPrevAc_ && prevAc_ >= smoothAc && prevAc_ > threshold) {
      if (lastBeatMs_ > 0) {
        uint32_t ibi = nowMs - lastBeatMs_;
        if (ibi >= 330 && ibi <= 1500) {
          recordIbi(ibi);
          lastBeatMs_ = nowMs;
        } else if (ibi > 1500) {
          lastBeatMs_ = nowMs;
        }
      } else {
        lastBeatMs_ = nowMs;
      }
    }

    prevPrevAc_ = prevAc_;
    prevAc_ = smoothAc;
  }

  if (lastBeatMs_ > 0 && (nowMs - lastBeatMs_ > 3500)) {
    reading_.ppgValid = false;
  }
#else
  (void)nowMs;
#endif
}

#ifdef MOCK_SENSORS
void SensorManager::setMockScenario(uint8_t scenario) {
  mockScenario_ = scenario;
  Serial.printf("[SENS] Mock scenario -> %u\n", scenario);
}
#endif

void SensorManager::update(uint32_t nowMs, SystemState currentState) {
#ifdef MOCK_SENSORS
  if (nowMs - lastMockMs_ < 200) return;
  lastMockMs_ = nowMs;

  float targetBpm = 75.0f;
  float targetRmssd = 43.0f;
  float targetAcc = 0.03f;

  if (currentState == STATE_HAPTIC_BREATHING) {
    // Simulasikan pemulihan fisiologis bertahap saat napas 4-6 aktif
    targetBpm = 77.0f;
    targetRmssd = 40.0f;
    targetAcc = 0.03f;
  } else if (currentState == STATE_CALIBRATING) {
    targetBpm = 74.0f;
    targetRmssd = 44.0f;
    targetAcc = 0.02f;
  } else {
    uint8_t effective = mockScenario_;
    if (effective == 0) {
      uint32_t cycle = (nowMs / 1000) % 42;
      if (cycle < 10) effective = 1;       // CALM
      else if (cycle < 20) effective = 2;  // ACTIVE_EXERCISE
      else if (cycle < 27) effective = 3;  // ELEVATED
      else effective = 4;                  // HIGH_STRESS
    }
    if (effective == 2) {
      targetBpm = 118.0f; targetRmssd = 25.0f; targetAcc = 0.62f;
    } else if (effective == 3) {
      targetBpm = 88.0f;  targetRmssd = 32.0f; targetAcc = 0.04f;
    } else if (effective == 4) {
      targetBpm = 99.0f;  targetRmssd = 22.0f; targetAcc = 0.04f;
    }
  }

  float wave = sinf(static_cast<float>(nowMs) * 0.0025f);
  reading_.bpm += (targetBpm + wave * 1.4f - reading_.bpm) * 0.15f;
  reading_.rmssd += (targetRmssd - wave * 1.6f - reading_.rmssd) * 0.15f;
  reading_.accelMag += (targetAcc + fabsf(wave) * 0.04f - reading_.accelMag) * 0.35f;
  reading_.ppgValid = true;
#else
  (void)currentState;
  updateMax30102(nowMs);
  if (nowMs - lastMpuMs_ >= MPU_SAMPLE_INTERVAL_MS) {
    lastMpuMs_ = nowMs;
    updateMpu6050();
  }
#endif
}
