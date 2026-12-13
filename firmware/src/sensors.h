#pragma once

#include <Arduino.h>
#include "types.h"

class SensorManager {
 public:
  void begin();
  void update(uint32_t nowMs, SystemState currentState);
  const SensorReading& reading() const { return reading_; }

 private:
  void initMpu6050();
  void updateMpu6050();
  void initMax30102();
  void updateMax30102(uint32_t nowMs);
  void recordIbi(float ibiMs);
  void recomputeHrv();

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

  float dcFilter_ = 0.0f;
  static constexpr uint8_t MA_SIZE = 7;
  float maBuf_[MA_SIZE] = {0.0f};
  uint8_t maIdx_ = 0;
  float prevAc_ = 0.0f;
  float prevPrevAc_ = 0.0f;
  float envelope_ = 50.0f;
};
