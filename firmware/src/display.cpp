#include "display.h"
#include <Wire.h>
#include <U8g2lib.h>
#include <stdio.h>
#include "config.h"

// Layar 0.42" onboard ESP32-C3 Mini (72x40 px SSD1306)
static U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// Heart bitmap 13x12 (resting) & 17x15 (beat pulse), format XBM LSB-first
static const uint8_t HEART_SMALL_W = 13;
static const uint8_t HEART_SMALL_H = 12;
static const uint8_t HEART_SMALL_BITS[] PROGMEM = {
  0x1C, 0x07,
  0xBE, 0x0F,
  0xF3, 0x1F,
  0xFB, 0x1F,
  0xFF, 0x1F,
  0xFE, 0x0F,
  0xFE, 0x0F,
  0xFC, 0x07,
  0xF8, 0x03,
  0xF0, 0x01,
  0xE0, 0x00,
  0x40, 0x00
};

static const uint8_t HEART_BIG_W = 17;
static const uint8_t HEART_BIG_H = 15;
static const uint8_t HEART_BIG_BITS[] PROGMEM = {
  0x3C, 0x78, 0x00,
  0x7E, 0xFC, 0x00,
  0xFF, 0xFE, 0x01,
  0xF3, 0xFF, 0x01,
  0xFB, 0xFF, 0x01,
  0xFF, 0xFF, 0x01,
  0xFF, 0xFF, 0x01,
  0xFE, 0xFF, 0x00,
  0xFC, 0x7F, 0x00,
  0xF8, 0x3F, 0x00,
  0xF0, 0x1F, 0x00,
  0xE0, 0x0F, 0x00,
  0xC0, 0x07, 0x00,
  0x80, 0x03, 0x00,
  0x00, 0x01, 0x00
};

// Profil pulsa ECG 9-step (tinggi dalam piksel relatif terhadap baseline bawah)
static const int8_t ECG_SHAPE[9] = { 1, 2, 0, -2, 9, -3, 1, 2, 0 };

// Arah 8 partikel sparkle di sekitar jantung (dx, dy)
static const int8_t PARTICLE_DIR[8][2] = {
  {  0, -1 }, {  1, -1 }, {  1,  0 }, {  1,  1 },
  {  0,  1 }, { -1,  1 }, { -1,  0 }, { -1, -1 }
};

void DisplayManager::begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.beginTransmission(I2C_ADDR_OLED);
  if (Wire.endTransmission() != 0) {
    Serial.println("[OLED] Layar 0x3C tidak terdeteksi - melanjutkan tanpa OLED");
    ready_ = false;
    return;
  }

  for (uint8_t i = 0; i < WAVE_WIDTH; i++) {
    waveBuf_[i] = 4;
  }

  u8g2.begin();
  u8g2.setContrast(120);
  u8g2.clearBuffer();
  u8g2.drawXBMP(8, 14, HEART_SMALL_W, HEART_SMALL_H, HEART_SMALL_BITS);
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(28, 22, "ASHA");
  u8g2.setFont(u8g2_font_4x6_tr);
  u8g2.drawStr(28, 31, "READY");
  u8g2.sendBuffer();
  ready_ = true;
}

void DisplayManager::pushWaveSample(uint32_t nowMs, bool active) {
  for (uint8_t i = 0; i < WAVE_WIDTH - 1; i++) {
    waveBuf_[i] = waveBuf_[i + 1];
  }

  int8_t val = 4;  // Baseline tengah-bawah di area tinggi 14 px (0..13)
  if (ecgStep_ > 0) {
    uint8_t idx = 9 - ecgStep_;
    val = 4 + ECG_SHAPE[idx];
    ecgStep_--;
  } else if (active) {
    // Riak halus saat menunggu detak berikutnya
    val = 4 + ((nowMs / 150) & 1 ? 0 : 1);
  }

  if (val < 1) val = 1;
  if (val > 13) val = 13;
  waveBuf_[WAVE_WIDTH - 1] = static_cast<uint8_t>(val);
}

void DisplayManager::drawHeartZone(
    uint32_t beatAgeMs,
    bool active,
    SystemState state,
    uint8_t phaseProgressPct) {
  const int16_t cx = 14;
  const int16_t cy = 20;

  bool expanded = false;
  if (state == STATE_HAPTIC_BREATHING) {
    expanded = (phaseProgressPct > 45);
  } else if (active && beatAgeMs < 150) {
    expanded = true;
  }

  if (expanded) {
    u8g2.drawXBMP(cx - HEART_BIG_W / 2, cy - HEART_BIG_H / 2, HEART_BIG_W, HEART_BIG_H, HEART_BIG_BITS);
  } else {
    u8g2.drawXBMP(cx - HEART_SMALL_W / 2, cy - HEART_SMALL_H / 2, HEART_SMALL_W, HEART_SMALL_H, HEART_SMALL_BITS);
  }

  // Ring gelombang denyut & partikel sparkle saat ada detak baru
  if (active && beatAgeMs < 360) {
    if (beatAgeMs < 200) {
      uint8_t r = 10 + static_cast<uint8_t>(beatAgeMs / 45);
      // Cincin lengkung di sisi kiri & kanan jantung agar tidak menabrak teks kanan
      u8g2.drawCircle(cx, cy, r, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_LOWER_LEFT);
      if (cx + r <= 30) {
        u8g2.drawCircle(cx, cy, r, U8G2_DRAW_UPPER_RIGHT | U8G2_DRAW_LOWER_RIGHT);
      }
    }

    int16_t dist = 9 + static_cast<int16_t>(beatAgeMs / 45);
    int16_t diag = (dist * 7) / 10;
    for (uint8_t i = 0; i < 8; i++) {
      // Bergantian tampil agar terlihat berkilau di 20 FPS
      if (beatAgeMs > 240 && (i & 1)) continue;
      int16_t step = (PARTICLE_DIR[i][0] != 0 && PARTICLE_DIR[i][1] != 0) ? diag : dist;
      int16_t px = cx + PARTICLE_DIR[i][0] * step;
      int16_t py = cy + PARTICLE_DIR[i][1] * step;
      if (px >= 1 && px <= 30 && py >= 1 && py <= 38) {
        u8g2.drawPixel(px, py);
      }
    }
  }
}

void DisplayManager::drawEcgZone() {
  const int16_t x0 = 33;
  const int16_t yBottom = 38;
  for (uint8_t i = 1; i < WAVE_WIDTH; i++) {
    int16_t y1 = yBottom - waveBuf_[i - 1];
    int16_t y2 = yBottom - waveBuf_[i];
    u8g2.drawLine(x0 + i - 1, y1, x0 + i, y2);
  }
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

  // Tangkap event detak baru dari MAX30102 / mock
  if (sensor.lastBeatMs != 0 && sensor.lastBeatMs != seenBeatMs_) {
    seenBeatMs_ = sensor.lastBeatMs;
    animBeatMs_ = nowMs;
    ecgStep_ = 9;
  }

  const bool pulseActive = sensor.fingerDetected || sensor.ppgValid;
  const uint32_t beatAgeMs = (animBeatMs_ > 0) ? (nowMs - animBeatMs_) : 9999;

  pushWaveSample(nowMs, pulseActive);

  char buf[16];
  u8g2.clearBuffer();

  // Kiri: jantung berdenyut + ring + partikel
  drawHeartZone(beatAgeMs, pulseActive, state, phaseProgressPct);

  // Indikator jaringan mungil di pojok kanan atas (M=MQTT, W=WiFi, .=Offline)
  u8g2.setFont(u8g2_font_4x6_tr);
  const char* netTag = mqttConnected ? "M" : (wifiConnected ? "W" : ".");
  u8g2.drawStr(68, 6, netTag);

  // Kanan atas: BPM / READING / CAL / HAPTIC
  if (state == STATE_CALIBRATING) {
    u8g2.setFont(u8g2_font_4x6_tr);
    snprintf(buf, sizeof(buf), "CAL %us", calRemainingSec);
    u8g2.drawStr(33, 12, buf);
    uint8_t pct = (calRemainingSec >= 30) ? 0 : static_cast<uint8_t>(((30 - calRemainingSec) * 100) / 30);
    u8g2.drawFrame(33, 16, 37, 5);
    uint8_t w = static_cast<uint8_t>((35UL * pct) / 100UL);
    if (w > 0) u8g2.drawBox(34, 17, w, 3);
  } else if (state == STATE_HAPTIC_BREATHING) {
    u8g2.setFont(u8g2_font_4x6_tr);
    snprintf(buf, sizeof(buf), "%s %d", breathPhaseShort(phase),
             sensor.ppgValid ? static_cast<int>(sensor.bpm + 0.5f) : 0);
    u8g2.drawStr(33, 12, buf);
    u8g2.drawFrame(33, 16, 37, 5);
    uint8_t w = static_cast<uint8_t>((35UL * phaseProgressPct) / 100UL);
    if (w > 0) u8g2.drawBox(34, 17, w, 3);
  } else if (!sensor.ppgValid) {
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(33, 12, sensor.fingerDetected ? "READING" : "NO FNGR");
    // Progress bar animasi halus seperti di referensi saat menunggu kunci BPM
    u8g2.drawFrame(33, 16, 37, 5);
    uint8_t barW = sensor.fingerDetected ? static_cast<uint8_t>(6 + ((nowMs / 80) % 30)) : 8;
    uint8_t barX = sensor.fingerDetected ? 34 : static_cast<uint8_t>(34 + ((nowMs / 90) % 27));
    if (barX + barW > 69) barW = 69 - barX;
    u8g2.drawBox(barX, 17, barW, 3);
  } else {
    // Angka BPM besar + label BPM & state singkat
    u8g2.setFont(u8g2_font_9x15B_tr);
    snprintf(buf, sizeof(buf), "%d", static_cast<int>(sensor.bpm + 0.5f));
    u8g2.drawStr(33, 15, buf);

    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(33, 22, "BPM");
    u8g2.drawStr(50, 22, systemStateShort(state));
  }

  // Kanan bawah: grafik ECG live scrolling
  drawEcgZone();

  u8g2.sendBuffer();
}
