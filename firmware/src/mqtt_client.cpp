#include "mqtt_client.h"
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "config.h"

static WiFiClient wifiNet;
static PubSubClient mqtt(wifiNet);

CommandHandler AshaMqttClient::commandHandler_ = nullptr;

static float round1(float v) {
  return roundf(v * 10.0f) / 10.0f;
}

void AshaMqttClient::begin(CommandHandler onCommand) {
  commandHandler_ = onCommand;

  snprintf(topicTelemetry_, sizeof(topicTelemetry_), "%s/%s/telemetry", MQTT_PREFIX, DEVICE_ID);
  snprintf(topicSession_, sizeof(topicSession_), "%s/%s/session", MQTT_PREFIX, DEVICE_ID);
  snprintf(topicCommand_, sizeof(topicCommand_), "%s/%s/command", MQTT_PREFIX, DEVICE_ID);
  snprintf(topicPpgDebug_, sizeof(topicPpgDebug_), "%s/%s/ppgdebug", MQTT_PREFIX, DEVICE_ID);

  WiFi.mode(WIFI_STA);
  // 11 dBm menjaga sinyal Wi-Fi stabil di jaringan kampus tanpa lonjakan arus setinggi default 20 dBm
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttemptMs_ = millis();

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  // Default buffer PubSubClient hanya 256 byte; telemetry butuh ~512, paket debug PPG ~900
  mqtt.setBufferSize(PPG_DEBUG_STREAM ? 1280 : 512);
  mqtt.setCallback(AshaMqttClient::rawCallback);

  Serial.printf("[NET] WiFi non-blocking dimulai -> %s | MQTT -> %s:%d\n",
                WIFI_SSID, MQTT_HOST, MQTT_PORT);
}

bool AshaMqttClient::isWifiConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool AshaMqttClient::isMqttConnected() const {
  return mqtt.connected();
}

void AshaMqttClient::ensureWifi(uint32_t nowMs) {
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted_) {
      configTime(0, 0, "pool.ntp.org", "time.nist.gov");
      ntpStarted_ = true;
      Serial.printf("[NET] WiFi tersambung, IP=%s\n", WiFi.localIP().toString().c_str());
    }
    return;
  }

  if (nowMs - lastWifiAttemptMs_ >= WIFI_RETRY_INTERVAL_MS) {
    lastWifiAttemptMs_ = nowMs;
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

void AshaMqttClient::ensureMqtt(uint32_t nowMs) {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqtt.connected()) return;

  if (nowMs - lastMqttAttemptMs_ < MQTT_RETRY_INTERVAL_MS) return;
  lastMqttAttemptMs_ = nowMs;

  char clientId[40];
  snprintf(clientId, sizeof(clientId), "asha-%s-%04lx", DEVICE_ID,
           static_cast<unsigned long>(esp_random() & 0xFFFF));

  if (mqtt.connect(clientId)) {
    mqtt.subscribe(topicCommand_);
    Serial.printf("[MQTT] Tersambung! Subscribed: %s\n", topicCommand_);
    if (hasQueuedSession_) {
      if (publishSession(queuedSession_)) {
        hasQueuedSession_ = false;
      }
    }
  }
}

void AshaMqttClient::loop(uint32_t nowMs) {
  ensureWifi(nowMs);
  ensureMqtt(nowMs);
  if (mqtt.connected()) {
    mqtt.loop();
  }
}

uint32_t AshaMqttClient::currentTimestampSec() const {
  time_t now = time(nullptr);
  if (now > 1700000000) {
    return static_cast<uint32_t>(now);
  }
  return millis() / 1000UL;
}

bool AshaMqttClient::publishTelemetry(
    SystemState state,
    MotionState motion,
    const SensorReading& sensor,
    const PersonalProfile& profile,
    bool hapticActive,
    BreathPhase phase) {
  if (!mqtt.connected()) return false;

  JsonDocument doc;
  doc["device_id"]                = DEVICE_ID;
  doc["timestamp"]                = currentTimestampSec();
  doc["bpm"]                      = round1(sensor.bpm);
  doc["rmssd"]                    = round1(sensor.rmssd);
  doc["accel_mag"]                = roundf(sensor.accelMag * 100.0f) / 100.0f;
  doc["motion_state"]             = motionStateToStr(motion);
  doc["stress_level"]             = systemStateToStr(state);
  doc["personal_threshold_bpm"]   = round1(profile.thresholdBpm);
  doc["personal_threshold_rmssd"] = round1(profile.thresholdRmssd);
  doc["haptic_active"]            = hapticActive;
  doc["breath_phase"]             = breathPhaseToStr(phase);

  char out[384];
  size_t len = serializeJson(doc, out, sizeof(out));
  if (len == 0 || len >= sizeof(out)) return false;
  return mqtt.publish(topicTelemetry_, out);
}

bool AshaMqttClient::publishSession(const SessionResult& session) {
  if (!mqtt.connected()) {
    // Offline fallback: simpan hasil sesi terakhir di RAM untuk dikirim otomatis saat online
    queuedSession_ = session;
    hasQueuedSession_ = true;
    Serial.println("[MQTT] Offline — hasil sesi diantrekan di RAM");
    return false;
  }

  JsonDocument doc;
  doc["device_id"]            = DEVICE_ID;
  doc["session_id"]           = session.sessionId;
  doc["trigger_type"]         = triggerTypeToStr(session.triggerType);
  doc["duration_sec"]         = session.durationSec;
  doc["bpm_before"]           = round1(session.bpmBefore);
  doc["bpm_after"]            = round1(session.bpmAfter);
  doc["rmssd_before"]         = round1(session.rmssdBefore);
  doc["rmssd_after"]          = round1(session.rmssdAfter);
  doc["recovery_delta_bpm"]   = round1(session.recoveryDeltaBpm);
  doc["recovery_delta_rmssd"] = round1(session.recoveryDeltaRmssd);

  char out[384];
  size_t len = serializeJson(doc, out, sizeof(out));
  if (len == 0 || len >= sizeof(out)) return false;
  return mqtt.publish(topicSession_, out);
}

bool AshaMqttClient::publishPpgDebug(const char* payload) {
  if (!mqtt.connected() || payload == nullptr || payload[0] == '\0') return false;
  return mqtt.publish(topicPpgDebug_, payload);
}

void AshaMqttClient::rawCallback(char* topic, uint8_t* payload, unsigned int length) {
  (void)topic;
  if (!commandHandler_ || length == 0 || length > 512) return;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload, length);
  if (err) {
    Serial.printf("[MQTT] Command JSON invalid: %s\n", err.c_str());
    return;
  }

  bool hasPwm = doc["pwm_intensity"].is<int>();
  int pwmVal = hasPwm ? doc["pwm_intensity"].as<int>() : DEFAULT_PWM_INTENSITY;

  bool hasPattern = doc["breath_pattern"].is<const char*>();
  BreathPattern pattern = PATTERN_4_6;
  if (hasPattern) {
    const char* p = doc["breath_pattern"].as<const char*>();
    if (strcmp(p, "4-4-4-4") == 0) pattern = PATTERN_4_4_4_4;
  }

  bool triggerRelax = doc["trigger_relaxation"] | false;
  bool recalibrate = doc["recalibrate_baseline"] | false;

  commandHandler_(hasPwm, pwmVal, hasPattern, pattern, triggerRelax, recalibrate);
}
