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
  bool ready_ = false;
  uint32_t lastDrawMs_ = 0;
};
