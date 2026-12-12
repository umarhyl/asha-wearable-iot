#pragma once

#include <Arduino.h>
#include "types.h"

using CommandHandler = void (*)(
    bool hasPwm,
    int pwmIntensity,
    bool hasPattern,
    BreathPattern pattern,
    bool triggerRelaxation,
    bool recalibrateBaseline);

class AshaMqttClient {
 public:
  void begin(CommandHandler onCommand);
  void loop(uint32_t nowMs);

  bool publishTelemetry(
      SystemState state,
      MotionState motion,
      const SensorReading& sensor,
      const PersonalProfile& profile,
      bool hapticActive,
      BreathPhase phase);

  bool publishSession(const SessionResult& session);
  bool publishPpgDebug(const char* payload);

  bool isWifiConnected() const;
  bool isMqttConnected() const;

 private:
  void ensureWifi(uint32_t nowMs);
  void ensureMqtt(uint32_t nowMs);
  uint32_t currentTimestampSec() const;
  static void rawCallback(char* topic, uint8_t* payload, unsigned int length);

  char topicTelemetry_[96] = {0};
  char topicSession_[96] = {0};
  char topicCommand_[96] = {0};
  char topicPpgDebug_[96] = {0};

  uint32_t lastWifiAttemptMs_ = 0;
  uint32_t lastMqttAttemptMs_ = 0;
  bool ntpStarted_ = false;
  bool hasQueuedSession_ = false;
  SessionResult queuedSession_{};

  static CommandHandler commandHandler_;
};
