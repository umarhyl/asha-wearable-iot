#pragma once

#include <Arduino.h>
#include "types.h"

class HapticController {
 public:
  void begin();
  BreathPhase update(uint32_t elapsedMs, bool active, BreathPattern pattern, uint8_t intensityPct);
  BreathPhase phase() const { return phase_; }
  uint8_t phaseProgressPct() const { return phaseProgressPct_; }

 private:
  void writeDuty(uint8_t duty);
  BreathPhase phase_ = BREATH_NONE;
  uint8_t phaseProgressPct_ = 0;
};
