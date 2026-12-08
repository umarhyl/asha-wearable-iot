#include "haptic.h"
#include <math.h>
#include "config.h"

void HapticController::begin() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_HAPTIC_PWM, HAPTIC_PWM_FREQ_HZ, HAPTIC_PWM_RES_BITS);
#else
  ledcSetup(HAPTIC_PWM_CHANNEL, HAPTIC_PWM_FREQ_HZ, HAPTIC_PWM_RES_BITS);
  ledcAttachPin(PIN_HAPTIC_PWM, HAPTIC_PWM_CHANNEL);
#endif
  writeDuty(0);
}

void HapticController::writeDuty(uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_HAPTIC_PWM, duty);
#else
  ledcWrite(HAPTIC_PWM_CHANNEL, duty);
#endif
}

BreathPhase HapticController::update(
    uint32_t elapsedMs, bool active, BreathPattern pattern, uint8_t intensityPct) {
  if (!active || intensityPct == 0) {
    phase_ = BREATH_NONE;
    phaseProgressPct_ = 0;
    writeDuty(0);
    return phase_;
  }

  const uint8_t clampedPct = intensityPct > 100 ? 100 : intensityPct;
  const float maxDuty = (255.0f * static_cast<float>(clampedPct)) / 100.0f;
  float dutyRatio = 0.0f;

  if (pattern == PATTERN_4_4_4_4) {
    const uint32_t pos = elapsedMs % 16000UL;
    if (pos < 4000UL) {
      phase_ = BREATH_INHALE;
      float t = static_cast<float>(pos) / 4000.0f;
      phaseProgressPct_ = static_cast<uint8_t>(t * 100.0f);
      dutyRatio = 0.5f * (1.0f - cosf(PI * t));
    } else if (pos < 8000UL) {
      phase_ = BREATH_HOLD_IN;
      phaseProgressPct_ = static_cast<uint8_t>(((pos - 4000UL) * 100UL) / 4000UL);
      dutyRatio = 0.35f;
    } else if (pos < 12000UL) {
      phase_ = BREATH_EXHALE;
      float t = static_cast<float>(pos - 8000UL) / 4000.0f;
      phaseProgressPct_ = static_cast<uint8_t>(t * 100.0f);
      dutyRatio = 0.5f * (1.0f - t);
    } else {
      phase_ = BREATH_HOLD_OUT;
      phaseProgressPct_ = static_cast<uint8_t>(((pos - 12000UL) * 100UL) / 4000UL);
      dutyRatio = 0.0f;
    }
  } else {
    // Resonant Breathing 4-6 (10 detik/siklus = 0.1 Hz / 6 napas per menit)
    const uint32_t pos = elapsedMs % 10000UL;
    if (pos < 4000UL) {
      phase_ = BREATH_INHALE;
      float t = static_cast<float>(pos) / 4000.0f;
      phaseProgressPct_ = static_cast<uint8_t>(t * 100.0f);
      // Fade-in lembut berbentuk kurva setengah kosinus agar terasa nyaman di kulit
      dutyRatio = 0.5f * (1.0f - cosf(PI * t));
    } else {
      phase_ = BREATH_EXHALE;
      uint32_t exhalePos = pos - 4000UL;
      phaseProgressPct_ = static_cast<uint8_t>((exhalePos * 100UL) / 6000UL);
      // Turun lembut di 2 detik awal hembusan lalu jeda tenang 4 detik
      dutyRatio = (exhalePos < 2000UL) ? (0.45f * (1.0f - static_cast<float>(exhalePos) / 2000.0f)) : 0.0f;
    }
  }

  writeDuty(static_cast<uint8_t>(constrain(dutyRatio * maxDuty, 0.0f, 255.0f)));
  return phase_;
}
