#pragma once

#include <Arduino.h>
#include "types.h"

class SensorManager {
 public:
  void begin();
  void update(uint32_t nowMs, SystemState currentState);
  const SensorReading& reading() const { return reading_; }

  // Satu sampel IR mentah (100 Hz) -> filter, deteksi detak, IBI, BPM/RMSSD.
  // Publik supaya bisa diuji tanpa sensor fisik.
  void processIrSample(uint32_t ir, uint32_t nowMs);

 private:
  void initMpu6050();
  void updateMpu6050();
  void initMax30102();
  void updateMax30102(uint32_t nowMs);
  void adjustIrLed(uint32_t nowMs);
  void resetPpgState(float dcSeed);
  void recordIbi(float ibiMs);
  void recomputeHrv();
  float recentMeanIbi() const;

  SensorReading reading_{75.0f, 42.0f, 0.02f, false, false, false, false, 0};
  uint32_t lastMpuMs_ = 0;

  static constexpr uint8_t IBI_BUF_SIZE = 20;
  float ibiBuf_[IBI_BUF_SIZE] = {0.0f};
  uint8_t ibiHead_ = 0;
  uint8_t ibiCount_ = 0;
  uint8_t ibiRejectStreak_ = 0;
  uint32_t lastBeatMs_ = 0;
  uint32_t sampleIndex_ = 0;
  double lastBeatSampleMs_ = 0.0;

  // Band-pass sederhana: high-pass (buang DC & napas) + 2x low-pass (~3 Hz, buang noise)
  float dcFilter_ = 0.0f;
  float lp1_ = 0.0f;
  float lp2_ = 0.0f;
  float prevAc_ = 0.0f;
  float prevPrevAc_ = 0.0f;
  float trough_ = 0.0f;     // titik terendah sejak detak terakhir
  float riseRef_ = 0.0f;    // tinggi kenaikan lembah->puncak yang khas (adaptif)
  float candVal_ = 0.0f;    // puncak kandidat yang menunggu konfirmasi
  float candRise_ = 0.0f;
  double candMs_ = -1.0;    // <0 = tidak ada kandidat

  uint8_t irAmp_ = 0;
  uint32_t lastAgcMs_ = 0;
};
