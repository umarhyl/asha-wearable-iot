#pragma once

#if defined(__has_include) && __has_include("secrets.h")
  #include "secrets.h"
#endif

#ifndef WIFI_SSID
  #define WIFI_SSID "YOUR_WIFI_SSID"
#endif
#ifndef WIFI_PASSWORD
  #define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif
#ifndef MQTT_HOST
  #define MQTT_HOST "broker.emqx.io"
#endif
#ifndef MQTT_PORT
  #define MQTT_PORT 1883
#endif
#ifndef MQTT_PREFIX
  #define MQTT_PREFIX "asha-its"
#endif
#ifndef DEVICE_ID
  #define DEVICE_ID "asha-01"
#endif

// Pinout ESP32-C3 Mini OLED 0.42" (menghindari strapping pins GPIO 2, 8, 9)

constexpr int PIN_I2C_SDA    = 5;
constexpr int PIN_I2C_SCL    = 6;
constexpr int PIN_HAPTIC_PWM = 4;
constexpr int PIN_BUTTON     = 3;

// Alamat I2C bus paralel
constexpr uint8_t I2C_ADDR_OLED     = 0x3C;
constexpr uint8_t I2C_ADDR_MAX30102 = 0x57;
constexpr uint8_t I2C_ADDR_MPU6050  = 0x68;

// Konstanta waktu & kalibrasi
constexpr uint32_t TELEMETRY_INTERVAL_MS      = 1000;
constexpr uint32_t DISPLAY_INTERVAL_MS        = 50;     // 20 FPS untuk animasi detak & grafik ECG
constexpr uint32_t MPU_SAMPLE_INTERVAL_MS     = 20;     // 50 Hz
constexpr uint32_t CALIBRATION_DURATION_MS    = 30000;  // 30 detik kalibrasi baseline (Munoz et al., 2015)
constexpr uint32_t CAL_SAMPLE_INTERVAL_MS     = 500;    // Sampling seragam 2 Hz selama kalibrasi
constexpr uint32_t BUTTON_DEBOUNCE_MS         = 50;
constexpr uint32_t BUTTON_HOLD_CALIBRATE_MS   = 3000;   // Tahan 3 detik = kalibrasi
constexpr uint32_t STRESS_SUSTAIN_MS          = 8000;   // Stres stabil 8 detik sebelum auto-haptik
constexpr uint32_t DEFAULT_SESSION_SEC        = 90;     // 1.5 menit panduan napas 4-6
constexpr uint32_t POST_EXERCISE_HOLDOFF_MS   = 150000; // 2.5 menit pemulihan HR/HRV setelah bergerak: belum deteksi stres
constexpr uint32_t AUTO_SESSION_COOLDOWN_MS   = 240000; // 4 menit jeda sebelum sesi OTOMATIS berikutnya
constexpr uint32_t POST_SESSION_SETTLE_MS     = 20000;  // ukur BPM/RMSSD "sesudah" 20 s setelah motor berhenti
constexpr float ADAPTIVE_THRESHOLD_STEP       = 0.2f;   // geser ambang 20% ke arah bacaan saat tombol ditekan
constexpr float ADAPTIVE_MIN_BPM_ABOVE_BASE   = 4.0f;   // ambang BPM tidak boleh turun di bawah baseline + 4
constexpr uint32_t WIFI_RETRY_INTERVAL_MS     = 10000;
constexpr uint32_t MQTT_RETRY_INTERVAL_MS     = 5000;

// Ambang batas default mengacu norma short-term dewasa muda (Shaffer & Ginsberg, 2017)
constexpr float DEFAULT_BASELINE_BPM          = 76.0f;
constexpr float DEFAULT_BASELINE_RMSSD        = 42.0f;
constexpr float DEFAULT_THRESHOLD_BPM         = 88.0f;  // baseline + 12 BPM
constexpr float DEFAULT_THRESHOLD_RMSSD       = 30.0f;  // ~72% dari baseline RMSSD
constexpr float THRESHOLD_RMSSD_MIN           = 18.0f;
constexpr float THRESHOLD_RMSSD_MAX           = 50.0f;
constexpr float MOTION_GATING_THRESHOLD_G     = 0.25f;
constexpr uint32_t PPG_FINGER_IR_THRESHOLD    = 30000;  // IR mentah di bawah ini = sensor tidak menempel kulit
constexpr float PPG_FIFO_PERIOD_MS            = 10.0f;  // 400 Hz internal / 4x avg = 100 Hz FIFO efektif
constexpr float IBI_ARTIFACT_DIFF_RATIO       = 0.25f;  // Tolak IBI yang beda >25% dari rata-rata IBI terakhir

// PPG pergelangan: sinyal jauh lebih lemah dari jari, jadi arus LED IR diatur otomatis (AGC)
// supaya level DC berada di tengah rentang ADC 18-bit (0..262143).
constexpr uint8_t PPG_IR_AMP_START            = 0x60;   // ~19 mA
constexpr uint8_t PPG_IR_AMP_MIN              = 0x10;
constexpr uint8_t PPG_IR_AMP_MAX              = 0xFF;   // 50 mA
constexpr uint8_t PPG_IR_AMP_STEP             = 0x10;
constexpr float PPG_DC_TARGET_LOW             = 70000.0f;
constexpr float PPG_DC_TARGET_HIGH            = 200000.0f;
constexpr uint32_t PPG_AGC_INTERVAL_MS        = 2000;
constexpr uint32_t PPG_MIN_REFRACTORY_MS      = 300;    // jeda minimal antar detak (maks ~200 BPM)
constexpr uint32_t PPG_NO_BEAT_TIMEOUT_MS     = 3500;   // tanpa detak valid selama ini = sinyal hilang
// Gerbang kualitas sinyal: BPM/RMSSD hanya dipakai kalau denyutnya teratur (autokorelasi 8 s)
// dan BPM dari hitungan detak cocok dengan BPM dari autokorelasi. Mencegah stres palsu dari noise.
constexpr float PPG_SQI_MIN                   = 0.6f;
constexpr float PPG_BPM_AGREE_RATIO           = 0.15f;
// Debug: kirim IR mentah 100 Hz (100 sampel/paket) ke topic <prefix>/<device>/ppgdebug.
// Matikan (false) setelah sinyal pergelangan beres agar hemat bandwidth.
constexpr bool PPG_DEBUG_STREAM               = true;

// Konfigurasi LEDC PWM motor getar
constexpr int HAPTIC_PWM_CHANNEL              = 0;
constexpr int HAPTIC_PWM_FREQ_HZ              = 5000;
constexpr int HAPTIC_PWM_RES_BITS             = 8;
constexpr uint8_t DEFAULT_PWM_INTENSITY       = 80;
