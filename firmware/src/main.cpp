#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "haptic.h"
#include "mqtt_client.h"
#include "sensors.h"
#include "state_machine.h"

static SensorManager sensors;
static AshaStateMachine stateMachine;
static HapticController haptic;
static DisplayManager display;
static AshaMqttClient mqttClient;

// State debounce tombol tactile (INPUT_PULLUP: LOW = ditekan)
static bool btnLastRaw = HIGH;
static bool btnStable = HIGH;
static uint32_t btnDebounceMs = 0;
static uint32_t btnPressStartMs = 0;
static bool btnLongHandled = false;
static uint32_t lastTelemetryMs = 0;

static void handleRemoteCommand(
    bool hasPwm,
    int pwmIntensity,
    bool hasPattern,
    BreathPattern pattern,
    bool triggerRelaxation,
    bool recalibrateBaseline) {
  stateMachine.applyRemoteCommand(
      millis(),
      sensors.reading(),
      hasPwm,
      pwmIntensity,
      hasPattern,
      pattern,
      triggerRelaxation,
      recalibrateBaseline);
}

static void pollButton(uint32_t nowMs) {
  bool raw = digitalRead(PIN_BUTTON);
  if (raw != btnLastRaw) {
    btnDebounceMs = nowMs;
    btnLastRaw = raw;
  }

  if (nowMs - btnDebounceMs >= BUTTON_DEBOUNCE_MS) {
    if (raw != btnStable) {
      btnStable = raw;
      if (btnStable == LOW) {
        btnPressStartMs = nowMs;
        btnLongHandled = false;
      } else if (!btnLongHandled) {
        stateMachine.onShortButtonPress(nowMs, sensors.reading());
      }
    }
  }

  if (btnStable == LOW && !btnLongHandled && (nowMs - btnPressStartMs >= BUTTON_HOLD_CALIBRATE_MS)) {
    btnLongHandled = true;
    stateMachine.onLongButtonPress(nowMs);
  }
}

#ifdef MOCK_SENSORS
static void pollSerialMockCommands(uint32_t nowMs) {
  while (Serial.available()) {
    char c = static_cast<char>(Serial.read());
    if (c >= '0' && c <= '4') {
      sensors.setMockScenario(static_cast<uint8_t>(c - '0'));
    } else if (c == 's' || c == 'S') {
      stateMachine.onShortButtonPress(nowMs, sensors.reading());
    } else if (c == 'l' || c == 'L') {
      stateMachine.onLongButtonPress(nowMs);
    }
  }
}
#endif

void setup() {
  // 80 MHz hemat baterai LiPo sambil tetap mendukung Wi-Fi penuh
  setCpuFrequencyMhz(80);
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // Hindari stall USB-CDC saat menyala dari baterai tanpa kabel USB
#endif
  delay(200);
  Serial.println("\n=== ASHA Firmware (ESP32-C3 Mini OLED 0.42\") ===");

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  sensors.begin();
  stateMachine.begin();
  haptic.begin();
  display.begin();
  mqttClient.begin(handleRemoteCommand);
}

void loop() {
  const uint32_t nowMs = millis();

  pollButton(nowMs);
#ifdef MOCK_SENSORS
  pollSerialMockCommands(nowMs);
#endif

  // Seluruh pipeline lokal (sensor -> state machine -> PWM haptik -> OLED) berjalan tanpa blocking jaringan
  sensors.update(nowMs, stateMachine.state());
  stateMachine.update(nowMs, sensors.reading());

  const BreathPhase phase = haptic.update(
      stateMachine.hapticElapsedMs(nowMs),
      stateMachine.isHapticActive(),
      stateMachine.settings().breathPattern,
      stateMachine.settings().pwmIntensity);

  mqttClient.loop(nowMs);

  if (stateMachine.hasPendingSession()) {
    SessionResult result = stateMachine.consumeSession();
    mqttClient.publishSession(result);
  }

  if (nowMs - lastTelemetryMs >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryMs = nowMs;
    mqttClient.publishTelemetry(
        stateMachine.state(),
        stateMachine.motionState(),
        sensors.reading(),
        stateMachine.profile(),
        stateMachine.isHapticActive(),
        phase);
  }

  display.update(
      nowMs,
      stateMachine.state(),
      sensors.reading(),
      phase,
      haptic.phaseProgressPct(),
      stateMachine.calibrationRemainingSec(nowMs),
      mqttClient.isWifiConnected(),
      mqttClient.isMqttConnected());
}
