// ASHA (Adaptive Stress & Haptic Assistant) — Versi Simulasi Wokwi Web
// Buka https://wokwi.com/projects/new/esp32-c3 lalu salin sketch.ino, diagram.json, dan libraries.txt.
//
// Pengganti komponen di Wokwi:
// - Potensiometer GPIO 0 = BPM (65..135 bpm)
// - Potensiometer GPIO 1 = HRV RMSSD (55..12 ms; putar kanan = HRV turun / makin stres)
// - MPU6050 I2C 0x68     = Akselerometer asli (klik modul saat run lalu geser slider X/Y/Z untuk Motion Gating)
// - LED Ungu GPIO 4      = Indikator PWM Motor Getar (nyala redup-terang 4s tarik, 6s hembus)
// - Tombol Biru GPIO 3   = Tekan singkat: Adaptive Learning + Relaksasi | Tahan 3 detik: Kalibrasi 30s
// - Wi-Fi Wokwi-GUEST    = Langsung kirim MQTT ke broker.emqx.io -> Dashboard Next.js lokal (asha-01)

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <Wire.h>
#include <math.h>
#include <time.h>

// ===== Konfigurasi Pin & Jaringan =====
constexpr int PIN_POT_BPM    = 0;
constexpr int PIN_POT_HRV    = 1;
constexpr int PIN_BUTTON     = 3;
constexpr int PIN_HAPTIC_PWM = 4;
constexpr int PIN_I2C_SDA    = 5;
constexpr int PIN_I2C_SCL    = 6;

constexpr uint8_t I2C_ADDR_MPU6050 = 0x68;

const char* WIFI_SSID   = "Wokwi-GUEST";
const char* WIFI_PASS   = "";
const char* MQTT_HOST   = "broker.emqx.io";
constexpr int MQTT_PORT = 1883;
const char* MQTT_PREFIX = "asha-its";
const char* DEVICE_ID   = "asha-01";

// ===== Timing & Ambang Batas =====
constexpr uint32_t TELEMETRY_INTERVAL_MS    = 1000;
constexpr uint32_t DISPLAY_INTERVAL_MS      = 250;
constexpr uint32_t SENSOR_INTERVAL_MS       = 50;
constexpr uint32_t CALIBRATION_DURATION_MS  = 30000;
constexpr uint32_t BUTTON_HOLD_CALIBRATE_MS = 3000;
constexpr uint32_t BUTTON_DEBOUNCE_MS       = 50;
constexpr uint32_t STRESS_SUSTAIN_MS        = 8000;
constexpr uint16_t SESSION_DURATION_SEC     = 30;  // 30s agar cepat diuji di Wokwi (real hardware: 90s)
constexpr float    MOTION_THRESHOLD_G       = 0.25f;

// ===== Enum & State =====
enum SystemState : uint8_t {
  STATE_CALIBRATING = 0,
  STATE_CALM,
  STATE_ACTIVE_EXERCISE,
  STATE_ELEVATED,
  STATE_HIGH_STRESS,
  STATE_HAPTIC_BREATHING
};

enum BreathPhase : uint8_t {
  BREATH_NONE = 0,
  BREATH_INHALE,
  BREATH_HOLD_IN,
  BREATH_EXHALE,
  BREATH_HOLD_OUT
};

enum BreathPattern : uint8_t { PATTERN_4_6 = 0, PATTERN_4_4_4_4 };
enum TriggerType : uint8_t { TRIGGER_AUTO = 0, TRIGGER_MANUAL, TRIGGER_REMOTE };

// ===== Objek Global =====
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
WiFiClient wifiNet;
PubSubClient mqtt(wifiNet);
Preferences prefs;

char topicTelemetry[64];
char topicSession[64];
char topicCommand[64];

SystemState currentState = STATE_CALM;
BreathPhase currentPhase = BREATH_NONE;
uint8_t phaseProgressPct = 0;

float bpm = 74.0f;
float rmssd = 45.0f;
float accelMag = 0.02f;
bool mpuOk = false;

float baselineBpm = 76.0f;
float baselineRmssd = 42.0f;
float thresholdBpm = 90.0f;
float thresholdRmssd = 30.0f;
uint32_t sessionCounter = 0;

uint8_t pwmIntensity = 80;
BreathPattern breathPattern = PATTERN_4_6;

uint32_t calStartMs = 0;
float calBpmSum = 0.0f, calRmssdSum = 0.0f;
uint32_t calSamples = 0;

uint32_t highStressSinceMs = 0;
uint32_t sessionStartMs = 0;
TriggerType activeTrigger = TRIGGER_AUTO;
float sessionBpmBefore = 0.0f, sessionRmssdBefore = 0.0f;

// Debounce tombol
bool btnLastRaw = HIGH, btnStable = HIGH, btnLongHandled = false;
uint32_t btnDebounceMs = 0, btnPressStartMs = 0;

// Timer loop non-blocking
uint32_t lastSensorMs = 0, lastTelemetryMs = 0, lastDisplayMs = 0;
uint32_t lastWifiRetryMs = 0, lastMqttRetryMs = 0;
bool ntpStarted = false;

// ===== Helper String =====
const char* stateToStr(SystemState s) {
  switch (s) {
    case STATE_CALIBRATING:      return "CALIBRATING";
    case STATE_CALM:             return "CALM";
    case STATE_ACTIVE_EXERCISE:  return "ACTIVE_EXERCISE";
    case STATE_ELEVATED:         return "ELEVATED";
    case STATE_HIGH_STRESS:      return "HIGH_STRESS";
    case STATE_HAPTIC_BREATHING: return "HAPTIC_BREATHING";
    default:                     return "CALM";
  }
}

const char* phaseToStr(BreathPhase p) {
  switch (p) {
    case BREATH_INHALE:   return "INHALE";
    case BREATH_HOLD_IN:  return "HOLD_IN";
    case BREATH_EXHALE:   return "EXHALE";
    case BREATH_HOLD_OUT: return "HOLD_OUT";
    default:              return "NONE";
  }
}

const char* triggerToStr(TriggerType t) {
  switch (t) {
    case TRIGGER_MANUAL: return "MANUAL";
    case TRIGGER_REMOTE: return "REMOTE";
    default:             return "AUTO";
  }
}

float round1(float v) { return roundf(v * 10.0f) / 10.0f; }

// ===== PWM Kompatibel Core 2.x & 3.x =====
void initHapticPwm() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_HAPTIC_PWM, 5000, 8);
#else
  ledcSetup(0, 5000, 8);
  ledcAttachPin(PIN_HAPTIC_PWM, 0);
#endif
}

void writeHapticDuty(uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_HAPTIC_PWM, duty);
#else
  ledcWrite(0, duty);
#endif
}

// ===== NVS Persistence =====
void loadProfile() {
  prefs.begin("asha", true);
  baselineBpm    = prefs.getFloat("base_bpm", 76.0f);
  baselineRmssd  = prefs.getFloat("base_hrv", 42.0f);
  thresholdBpm   = prefs.getFloat("thr_bpm", 90.0f);
  thresholdRmssd = prefs.getFloat("thr_hrv", 30.0f);
  sessionCounter = prefs.getUInt("sess_cnt", 0);
  pwmIntensity   = prefs.getUChar("pwm", 80);
  breathPattern  = static_cast<BreathPattern>(prefs.getUChar("pat", PATTERN_4_6));
  prefs.end();
}

void saveProfile() {
  prefs.begin("asha", false);
  prefs.putFloat("base_bpm", baselineBpm);
  prefs.putFloat("base_hrv", baselineRmssd);
  prefs.putFloat("thr_bpm", thresholdBpm);
  prefs.putFloat("thr_hrv", thresholdRmssd);
  prefs.putUInt("sess_cnt", sessionCounter);
  prefs.putUChar("pwm", pwmIntensity);
  prefs.putUChar("pat", static_cast<uint8_t>(breathPattern));
  prefs.end();
}

// ===== Sensor (Potensiometer PPG + MPU6050 I2C Asli) =====
void initMpu6050() {
  Wire.beginTransmission(I2C_ADDR_MPU6050);
  Wire.write(0x6B);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) {
    Serial.println("[MPU6050] Tidak terdeteksi di 0x68!");
    mpuOk = false;
    return;
  }
  Wire.beginTransmission(I2C_ADDR_MPU6050);
  Wire.write(0x1C);
  Wire.write(0x00);
  Wire.endTransmission();
  mpuOk = true;
  Serial.println("[MPU6050] Siap di 0x68");
}

void updateSensors(uint32_t nowMs) {
  if (nowMs - lastSensorMs < SENSOR_INTERVAL_MS) return;
  lastSensorMs = nowMs;

  // Potensiometer 0..4095 -> BPM (65..135) & HRV RMSSD (55..12 ms)
  float rawBpm = 65.0f + (static_cast<float>(analogRead(PIN_POT_BPM)) / 4095.0f) * 70.0f;
  float rawHrv = 55.0f - (static_cast<float>(analogRead(PIN_POT_HRV)) / 4095.0f) * 43.0f;
  bpm   = 0.80f * bpm + 0.20f * rawBpm;
  rmssd = 0.80f * rmssd + 0.20f * rawHrv;

  if (mpuOk) {
    Wire.beginTransmission(I2C_ADDR_MPU6050);
    Wire.write(0x3B);
    if (Wire.endTransmission(false) == 0 && Wire.requestFrom(I2C_ADDR_MPU6050, (uint8_t)6) == 6) {
      int16_t rx = (Wire.read() << 8) | Wire.read();
      int16_t ry = (Wire.read() << 8) | Wire.read();
      int16_t rz = (Wire.read() << 8) | Wire.read();
      float ax = rx / 16384.0f, ay = ry / 16384.0f, az = rz / 16384.0f;
      float dyn = fabsf(sqrtf(ax * ax + ay * ay + az * az) - 1.0f);
      accelMag = 0.75f * accelMag + 0.25f * dyn;
    }
  }
}

// ===== MQTT =====
void publishSession(uint16_t durSec) {
  sessionCounter++;
  saveProfile();

  char sessId[24];
  snprintf(sessId, sizeof(sessId), "sess-%03lu", (unsigned long)sessionCounter);
  float deltaBpm = bpm - sessionBpmBefore;
  float deltaRmssd = rmssd - sessionRmssdBefore;

  Serial.printf("[SESSION] %s (%s, %us) BPM %.1f->%.1f (%.1f) | HRV %.1f->%.1f (%+.1f)\n",
                sessId, triggerToStr(activeTrigger), durSec,
                sessionBpmBefore, bpm, deltaBpm, sessionRmssdBefore, rmssd, deltaRmssd);

  if (!mqtt.connected()) return;
  JsonDocument doc;
  doc["device_id"]            = DEVICE_ID;
  doc["session_id"]           = sessId;
  doc["trigger_type"]         = triggerToStr(activeTrigger);
  doc["duration_sec"]         = durSec;
  doc["bpm_before"]           = round1(sessionBpmBefore);
  doc["bpm_after"]            = round1(bpm);
  doc["rmssd_before"]         = round1(sessionRmssdBefore);
  doc["rmssd_after"]          = round1(rmssd);
  doc["recovery_delta_bpm"]   = round1(deltaBpm);
  doc["recovery_delta_rmssd"] = round1(deltaRmssd);

  char out[384];
  size_t len = serializeJson(doc, out, sizeof(out));
  if (len > 0 && len < sizeof(out)) mqtt.publish(topicSession, out);
}

void startCalibration(uint32_t nowMs) {
  currentState = STATE_CALIBRATING;
  calStartMs = nowMs;
  calBpmSum = 0.0f;
  calRmssdSum = 0.0f;
  calSamples = 0;
  highStressSinceMs = 0;
  Serial.println("[ASHA] Kalibrasi baseline 30 detik dimulai...");
}

void startHaptic(uint32_t nowMs, TriggerType trigger) {
  currentState = STATE_HAPTIC_BREATHING;
  sessionStartMs = nowMs;
  activeTrigger = trigger;
  sessionBpmBefore = bpm;
  sessionRmssdBefore = rmssd;
  highStressSinceMs = 0;
  Serial.printf("[ASHA] Mulai panduan napas haptik (%s)\n", triggerToStr(trigger));
}

void onMqttCommand(char* topic, uint8_t* payload, unsigned int length) {
  (void)topic;
  if (length == 0 || length > 512) return;
  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) return;

  bool changed = false;
  if (doc["pwm_intensity"].is<int>()) {
    pwmIntensity = static_cast<uint8_t>(constrain(doc["pwm_intensity"].as<int>(), 0, 100));
    changed = true;
  }
  if (doc["breath_pattern"].is<const char*>()) {
    breathPattern = (strcmp(doc["breath_pattern"].as<const char*>(), "4-4-4-4") == 0)
                        ? PATTERN_4_4_4_4
                        : PATTERN_4_6;
    changed = true;
  }
  if (changed) saveProfile();

  if (doc["recalibrate_baseline"] | false) {
    startCalibration(millis());
  } else if (doc["trigger_relaxation"] | false) {
    startHaptic(millis(), TRIGGER_REMOTE);
  }
  Serial.printf("[MQTT CMD] pwm=%u%% pattern=%s\n",
                pwmIntensity, breathPattern == PATTERN_4_4_4_4 ? "4-4-4-4" : "4-6");
}

void loopNetwork(uint32_t nowMs) {
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted) {
      configTime(0, 0, "pool.ntp.org");
      ntpStarted = true;
      Serial.printf("[WIFI] Tersambung! IP=%s\n", WiFi.localIP().toString().c_str());
    }
    if (!mqtt.connected() && (nowMs - lastMqttRetryMs >= 5000)) {
      lastMqttRetryMs = nowMs;
      char cid[32];
      snprintf(cid, sizeof(cid), "asha-wokwi-%04lx", (unsigned long)(esp_random() & 0xFFFF));
      if (mqtt.connect(cid)) {
        mqtt.subscribe(topicCommand);
        Serial.printf("[MQTT] Tersambung ke %s | Sub: %s\n", MQTT_HOST, topicCommand);
      }
    }
    if (mqtt.connected()) mqtt.loop();
  } else if (nowMs - lastWifiRetryMs >= 10000) {
    lastWifiRetryMs = nowMs;
    WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  }
}

void publishTelemetry() {
  if (!mqtt.connected()) return;
  time_t ts = time(nullptr);
  uint32_t stamp = (ts > 1700000000) ? (uint32_t)ts : (millis() / 1000UL);

  JsonDocument doc;
  doc["device_id"]                = DEVICE_ID;
  doc["timestamp"]                = stamp;
  doc["bpm"]                      = round1(bpm);
  doc["rmssd"]                    = round1(rmssd);
  doc["accel_mag"]                = roundf(accelMag * 100.0f) / 100.0f;
  doc["motion_state"]             = (accelMag >= MOTION_THRESHOLD_G) ? "MOVING" : "STILL";
  doc["stress_level"]             = stateToStr(currentState);
  doc["personal_threshold_bpm"]   = round1(thresholdBpm);
  doc["personal_threshold_rmssd"] = round1(thresholdRmssd);
  doc["haptic_active"]            = (currentState == STATE_HAPTIC_BREATHING);
  doc["breath_phase"]             = phaseToStr(currentPhase);

  char out[384];
  size_t len = serializeJson(doc, out, sizeof(out));
  if (len > 0 && len < sizeof(out)) mqtt.publish(topicTelemetry, out);
}

// ===== State Machine, Tombol, Haptik, OLED =====
void pollButton(uint32_t nowMs) {
  bool raw = digitalRead(PIN_BUTTON);
  if (raw != btnLastRaw) {
    btnDebounceMs = nowMs;
    btnLastRaw = raw;
  }
  if (nowMs - btnDebounceMs >= BUTTON_DEBOUNCE_MS && raw != btnStable) {
    btnStable = raw;
    if (btnStable == LOW) {
      btnPressStartMs = nowMs;
      btnLongHandled = false;
    } else if (!btnLongHandled) {
      if (currentState == STATE_HAPTIC_BREATHING) {
        uint16_t dur = (nowMs - sessionStartMs) / 1000;
        if (dur >= 5) publishSession(dur);
        currentState = STATE_CALM;
      } else {
        if (accelMag < MOTION_THRESHOLD_G) {
          thresholdBpm   = constrain((thresholdBpm + bpm) * 0.5f, 70.0f, 130.0f);
          thresholdRmssd = constrain((thresholdRmssd + rmssd) * 0.5f, 15.0f, 65.0f);
          saveProfile();
          Serial.printf("[ADAPTIVE] Threshold baru: BPM=%.1f HRV=%.1f\n", thresholdBpm, thresholdRmssd);
        }
        startHaptic(nowMs, TRIGGER_MANUAL);
      }
    }
  }
  if (btnStable == LOW && !btnLongHandled && (nowMs - btnPressStartMs >= BUTTON_HOLD_CALIBRATE_MS)) {
    btnLongHandled = true;
    startCalibration(nowMs);
  }
}

void updateStateMachine(uint32_t nowMs) {
  if (currentState == STATE_CALIBRATING) {
    if (accelMag < MOTION_THRESHOLD_G) {
      calBpmSum += bpm;
      calRmssdSum += rmssd;
      calSamples++;
    }
    if (nowMs - calStartMs >= CALIBRATION_DURATION_MS) {
      if (calSamples > 0) {
        baselineBpm    = calBpmSum / calSamples;
        baselineRmssd  = calRmssdSum / calSamples;
        thresholdBpm   = constrain(baselineBpm + 12.0f, 72.0f, 130.0f);
        thresholdRmssd = constrain(baselineRmssd * 0.72f, 18.0f, 65.0f);
        saveProfile();
        Serial.printf("[CAL] Selesai! Thr BPM=%.1f HRV=%.1f\n", thresholdBpm, thresholdRmssd);
      }
      currentState = STATE_CALM;
    }
    return;
  }

  if (currentState == STATE_HAPTIC_BREATHING) {
    if (nowMs - sessionStartMs >= (uint32_t)SESSION_DURATION_SEC * 1000UL) {
      publishSession(SESSION_DURATION_SEC);
      currentState = STATE_CALM;
    }
    return;
  }

  if (accelMag >= MOTION_THRESHOLD_G) {
    currentState = STATE_ACTIVE_EXERCISE;
    highStressSinceMs = 0;
    return;
  }

  bool highStress = (bpm >= thresholdBpm) && (rmssd <= thresholdRmssd);
  bool elevated   = (bpm >= thresholdBpm - 5.0f) || (rmssd <= thresholdRmssd + 4.0f);

  if (highStress) {
    currentState = STATE_HIGH_STRESS;
    if (highStressSinceMs == 0) highStressSinceMs = nowMs;
    else if (nowMs - highStressSinceMs >= STRESS_SUSTAIN_MS) {
      startHaptic(nowMs, TRIGGER_AUTO);
    }
  } else if (elevated) {
    currentState = STATE_ELEVATED;
    highStressSinceMs = 0;
  } else {
    currentState = STATE_CALM;
    highStressSinceMs = 0;
  }
}

void updateHaptic(uint32_t nowMs) {
  if (currentState != STATE_HAPTIC_BREATHING || pwmIntensity == 0) {
    currentPhase = BREATH_NONE;
    phaseProgressPct = 0;
    writeHapticDuty(0);
    return;
  }

  uint32_t elapsed = nowMs - sessionStartMs;
  float maxDuty = (255.0f * (pwmIntensity > 100 ? 100 : pwmIntensity)) / 100.0f;
  float ratio = 0.0f;

  if (breathPattern == PATTERN_4_4_4_4) {
    uint32_t pos = elapsed % 16000UL;
    if (pos < 4000UL) {
      currentPhase = BREATH_INHALE;
      float t = pos / 4000.0f;
      phaseProgressPct = (uint8_t)(t * 100.0f);
      ratio = 0.5f * (1.0f - cosf(PI * t));
    } else if (pos < 8000UL) {
      currentPhase = BREATH_HOLD_IN;
      phaseProgressPct = (uint8_t)(((pos - 4000UL) * 100UL) / 4000UL);
      ratio = 0.35f;
    } else if (pos < 12000UL) {
      currentPhase = BREATH_EXHALE;
      float t = (pos - 8000UL) / 4000.0f;
      phaseProgressPct = (uint8_t)(t * 100.0f);
      ratio = 0.5f * (1.0f - t);
    } else {
      currentPhase = BREATH_HOLD_OUT;
      phaseProgressPct = (uint8_t)(((pos - 12000UL) * 100UL) / 4000UL);
      ratio = 0.0f;
    }
  } else {
    uint32_t pos = elapsed % 10000UL;
    if (pos < 4000UL) {
      currentPhase = BREATH_INHALE;
      float t = pos / 4000.0f;
      phaseProgressPct = (uint8_t)(t * 100.0f);
      ratio = 0.5f * (1.0f - cosf(PI * t));
    } else {
      currentPhase = BREATH_EXHALE;
      uint32_t ex = pos - 4000UL;
      phaseProgressPct = (uint8_t)((ex * 100UL) / 6000UL);
      ratio = (ex < 2000UL) ? (0.45f * (1.0f - ex / 2000.0f)) : 0.0f;
    }
  }

  writeHapticDuty((uint8_t)constrain(ratio * maxDuty, 0.0f, 255.0f));
}

void updateDisplay(uint32_t nowMs) {
  if (nowMs - lastDisplayMs < DISPLAY_INTERVAL_MS) return;
  lastDisplayMs = nowMs;

  char buf[32];
  u8g2.clearBuffer();

  // Header
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawStr(0, 10, stateToStr(currentState));
  const char* net = mqtt.connected() ? "MQTT" : (WiFi.status() == WL_CONNECTED ? "WIFI" : "OFF");
  u8g2.drawStr(100, 10, net);
  u8g2.drawHLine(0, 13, 128);

  // Body
  if (currentState == STATE_CALIBRATING) {
    uint32_t elapsed = nowMs - calStartMs;
    uint32_t rem = (elapsed >= CALIBRATION_DURATION_MS) ? 0 : (CALIBRATION_DURATION_MS - elapsed + 999) / 1000;
    u8g2.setFont(u8g2_font_9x15B_tr);
    snprintf(buf, sizeof(buf), "CAL %lus", (unsigned long)rem);
    u8g2.drawStr(22, 36, buf);
  } else {
    u8g2.setFont(u8g2_font_9x15B_tr);
    snprintf(buf, sizeof(buf), "%.0f", bpm);
    u8g2.drawStr(0, 34, buf);
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(34, 34, "BPM");

    snprintf(buf, sizeof(buf), "HRV:%.0fms", rmssd);
    u8g2.drawStr(66, 34, buf);
  }

  // Baris 3: Threshold & Motion
  u8g2.setFont(u8g2_font_5x7_tr);
  snprintf(buf, sizeof(buf), "Thr:%.0f/%.0f  Acc:%.2fg", thresholdBpm, thresholdRmssd, accelMag);
  u8g2.drawStr(0, 47, buf);

  // Baris 4: Fase Napas + Progress Bar
  if (currentState == STATE_HAPTIC_BREATHING) {
    u8g2.drawStr(0, 61, phaseToStr(currentPhase));
    u8g2.drawFrame(46, 54, 80, 8);
    uint8_t w = (uint8_t)((78UL * phaseProgressPct) / 100UL);
    if (w > 0) u8g2.drawBox(47, 55, w, 6);
  } else {
    snprintf(buf, sizeof(buf), "Motion: %s", (accelMag >= MOTION_THRESHOLD_G) ? "MOVING" : "STILL");
    u8g2.drawStr(0, 61, buf);
  }

  u8g2.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== ASHA Wokwi Web Simulation ===");

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  u8g2.begin();
  initMpu6050();
  initHapticPwm();
  loadProfile();

  snprintf(topicTelemetry, sizeof(topicTelemetry), "%s/%s/telemetry", MQTT_PREFIX, DEVICE_ID);
  snprintf(topicSession, sizeof(topicSession), "%s/%s/session", MQTT_PREFIX, DEVICE_ID);
  snprintf(topicCommand, sizeof(topicCommand), "%s/%s/command", MQTT_PREFIX, DEVICE_ID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  lastWifiRetryMs = millis();

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setCallback(onMqttCommand);
}

void loop() {
  uint32_t nowMs = millis();
  pollButton(nowMs);
  updateSensors(nowMs);
  updateStateMachine(nowMs);
  updateHaptic(nowMs);
  loopNetwork(nowMs);

  if (nowMs - lastTelemetryMs >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryMs = nowMs;
    publishTelemetry();
  }
  updateDisplay(nowMs);
}
