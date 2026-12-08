#include "display.h"
#include <Wire.h>
#include <U8g2lib.h>
#include <stdio.h>
#include "config.h"

// Layar 0.42" onboard ESP32-C3 Mini (72x40 px SSD1306)
static U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

void DisplayManager::begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.beginTransmission(I2C_ADDR_OLED);
  if (Wire.endTransmission() != 0) {
    Serial.println("[OLED] Layar 0x3C tidak terdeteksi — melanjutkan tanpa OLED");
    ready_ = false;
    return;
  }

  u8g2.begin();
  u8g2.setContrast(200);
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(16, 18, "ASHA");
  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.drawStr(8, 32, "Starting...");
  u8g2.sendBuffer();
  ready_ = true;
}

void DisplayManager::update(
    uint32_t nowMs,
    SystemState state,
    const SensorReading& sensor,
    BreathPhase phase,
    uint8_t phaseProgressPct,
    uint16_t calRemainingSec,
    bool wifiConnected,
    bool mqttConnected) {
  if (!ready_ || (nowMs - lastDrawMs_ < DISPLAY_INTERVAL_MS)) return;
  lastDrawMs_ = nowMs;

  char lineBuf[24];
  u8g2.clearBuffer();

  // Baris atas: State singkat + indikator koneksi (M=MQTT, W=WiFi, -=Offline)
  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.drawStr(0, 7, systemStateShort(state));
  const char* netTag = mqttConnected ? "MQ" : (wifiConnected ? "WF" : "--");
  u8g2.drawStr(60, 7, netTag);
  u8g2.drawHLine(0, 9, 72);

  // Baris tengah: BPM utama atau hitung mundur kalibrasi
  if (state == STATE_CALIBRATING) {
    u8g2.setFont(u8g2_font_6x12_tr);
    snprintf(lineBuf, sizeof(lineBuf), "CAL %us", calRemainingSec);
    u8g2.drawStr(6, 25, lineBuf);
  } else {
    u8g2.setFont(u8g2_font_9x15B_tr);
    if (sensor.ppgValid) {
      snprintf(lineBuf, sizeof(lineBuf), "%3d", static_cast<int>(sensor.bpm + 0.5f));
    } else {
      snprintf(lineBuf, sizeof(lineBuf), "---");
    }
    u8g2.drawStr(0, 26, lineBuf);
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(32, 24, "BPM");
  }

  // Baris bawah: Fase napas + bar progres saat haptik aktif, atau nilai HRV RMSSD
  u8g2.setFont(u8g2_font_5x7_tr);
  if (state == STATE_HAPTIC_BREATHING) {
    u8g2.drawStr(0, 39, breathPhaseShort(phase));
    u8g2.drawFrame(22, 33, 50, 6);
    uint8_t fillW = static_cast<uint8_t>((48UL * phaseProgressPct) / 100UL);
    if (fillW > 0) u8g2.drawBox(23, 34, fillW, 4);
  } else {
    snprintf(lineBuf, sizeof(lineBuf), "HRV:%2d", static_cast<int>(sensor.rmssd + 0.5f));
    u8g2.drawStr(0, 39, lineBuf);
  }

  u8g2.sendBuffer();
}
