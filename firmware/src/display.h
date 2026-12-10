#pragma once

#include <Arduino.h>
#include "types.h"

class DisplayManager {
 public:
  void begin();
  void update(
      uint32_t nowMs,
      SystemState state,
      const SensorReading& sensor,
      BreathPhase phase,
      uint8_t phaseProgressPct,
      uint16_t calRemainingSec,
      bool wifiConnected,
      bool mqttConnected);

  private:
   void pushWaveSample(uint32_t nowMs, bool active);
   void drawHeartZone(uint32_t beatAgeMs, bool active, SystemState state, uint8_t phaseProgressPct);
   void drawEcgZone();

   static constexpr uint8_t WAVE_WIDTH = 38;
   bool ready_ = false;
   uint32_t lastDrawMs_ = 0;
   uint32_t seenBeatMs_ = 0;
   uint32_t animBeatMs_ = 0;
   uint8_t ecgStep_ = 0;
   uint8_t waveBuf_[WAVE_WIDTH] = {0};
};
