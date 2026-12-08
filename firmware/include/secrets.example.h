#pragma once

// Salin file ini menjadi firmware/include/secrets.h lalu isi kredensial Wi-Fi & broker Anda.
// secrets.h sudah masuk .gitignore agar password tidak ikut ter-commit.

#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

#define MQTT_HOST       "broker.emqx.io"
#define MQTT_PORT       1883
#define MQTT_PREFIX     "asha-its"
#define DEVICE_ID       "asha-01"
