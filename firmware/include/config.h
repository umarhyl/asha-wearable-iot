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
// Verifikasi jalur SDA/SCL board fisik Anda pada Hari 1-2 sebelum penyolderan permanen.
constexpr int PIN_I2C_SDA    = 5;
constexpr int PIN_I2C_SCL    = 6;
constexpr int PIN_HAPTIC_PWM = 4;  // Ke basis transistor NPN (2N2222/S8050) via R 1kOhm
constexpr int PIN_BUTTON     = 3;  // Tactile switch ke GND (INPUT_PULLUP)

// Alamat I2C bus paralel
constexpr uint8_t I2C_ADDR_OLED     = 0x3C;
constexpr uint8_t I2C_ADDR_MAX30102 = 0x57;
constexpr uint8_t I2C_ADDR_MPU6050  = 0x68;

// Konstanta waktu & kalibrasi
constexpr uint32_t TELEMETRY_INTERVAL_MS      = 1000;
constexpr uint32_t DISPLAY_INTERVAL_MS        = 250;
constexpr uint32_t MPU_SAMPLE_INTERVAL_MS     = 20;     // 50 Hz
constexpr uint32_t CALIBRATION_DURATION_MS    = 30000;  // 30 detik kalibrasi baseline
constexpr uint32_t BUTTON_DEBOUNCE_MS         = 50;
constexpr uint32_t BUTTON_HOLD_CALIBRATE_MS   = 3000;   // Tahan 3 detik = kalibrasi
constexpr uint32_t STRESS_SUSTAIN_MS          = 8000;   // Stres stabil 8 detik sebelum auto-haptik
constexpr uint32_t DEFAULT_SESSION_SEC        = 90;     // 1.5 menit panduan napas 4-6
constexpr uint32_t WIFI_RETRY_INTERVAL_MS     = 10000;
constexpr uint32_t MQTT_RETRY_INTERVAL_MS     = 5000;

// Ambang batas default sebelum kalibrasi pertama (disimpan ke NVS Preferences setelah kalibrasi)
constexpr float DEFAULT_BASELINE_BPM          = 76.0f;
constexpr float DEFAULT_BASELINE_RMSSD        = 42.0f;
constexpr float DEFAULT_THRESHOLD_BPM         = 90.0f;
constexpr float DEFAULT_THRESHOLD_RMSSD       = 30.0f;
constexpr float MOTION_GATING_THRESHOLD_G     = 0.25f;
constexpr uint32_t PPG_FINGER_IR_THRESHOLD    = 30000;

// Konfigurasi LEDC PWM motor getar
constexpr int HAPTIC_PWM_CHANNEL              = 0;
constexpr int HAPTIC_PWM_FREQ_HZ              = 5000;
constexpr int HAPTIC_PWM_RES_BITS             = 8;
constexpr uint8_t DEFAULT_PWM_INTENSITY       = 80;
