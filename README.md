# ASHA (Adaptive Stress & Haptic Assistant)

Final Project mata kuliah Internet of Things, Teknologi Informasi ITS.

ASHA adalah prototipe gelang IoT berbasis ESP32-C3 Mini (OLED 0.42") yang membaca BPM dan HRV (RMSSD) lewat sensor MAX30102, lalu menyaring gerakan tubuh pakai MPU6050 supaya kenaikan detak jantung saat jalan atau olahraga tidak dianggap stres. Kalau stres terdeteksi saat posisi diam, dua motor getar koin langsung memandu napas ritmis 4 detik tarik dan 6 detik hembus, sementara datanya dikirim real-time lewat MQTT ke web dashboard.

Catatan: alat ini hanya prototipe pemantau indikator stres dan bantu relaksasi, bukan alat diagnosis medis.

## Struktur Folder

- `firmware/` : kode ESP32-C3 (PlatformIO / Arduino C++), termasuk versi Wokwi di `firmware/wokwi-web/`
- `web/` : dashboard Next.js (live monitor MQTT WebSocket, kontrol motor getar, riwayat sesi, alert Telegram/Discord)
- `scripts/mock-publisher/` : script Node.js untuk simulasi payload MQTT kalau hardware sedang tidak dicolok
- `hardware/` : desain 3D casing (`.stl`, `.step`, `.glb`, `.scad`, script CAD) dan `PRINT_SETTINGS.md`
- `docs/` : slide progress dan video simulasi rangkaian
- `PROJECT_SPEC.md` : spesifikasi lengkap, RAB, dan skenario pengujian

## Pinout Utama (ESP32-C3 Mini OLED 0.42")

| Komponen | Koneksi ke ESP32-C3 | Catatan |
| :--- | :--- | :--- |
| OLED 0.42" Onboard (`0x3C`) | `GPIO 5` (SDA), `GPIO 6` (SCL) | Default board |
| MAX30102 (`0x57`) | `V3`, `GND`, `GPIO 5` (SDA), `GPIO 6` (SCL) | Bus I2C paralel |
| GY-521 MPU6050 (`0x68`) | `V3`, `GND`, `GPIO 5` (SDA), `GPIO 6` (SCL) | Urutan pin SCL/SDA kebalik dari MAX30102 |
| 2x Motor Getar Koin 3V | `GPIO 4` (PWM) -> R `1k` -> `2N2222` + dioda `1N4148` | Daya motor dari `V5` / `OUT+` baterai |
| Tombol Kalibrasi | `GPIO 3` dan `GND` | `INPUT_PULLUP`, tekan singkat = trigger/adapt, tahan 3 detik = kalibrasi |

Daya nirkabel memakai baterai LiPo 3.7V 500mAh ke `TP4056` (`B+`/`B-`), lalu `OUT+` lewat saklar geser ON/OFF ke `V5` dan motor. Pastikan saklar baterai selalu di posisi OFF saat colok USB-C ke ESP32-C3.

## Cara Menjalankan

### 1. Web Dashboard

```bash
cd web
cp .env.example .env.local
npm install
npm run dev
```

Buka `http://localhost:3000`. Isi `TELEGRAM_BOT_TOKEN`/`TELEGRAM_CHAT_ID` atau `DISCORD_WEBHOOK_URL` di `web/.env.local` kalau mau mengaktifkan notifikasi eskalasi.

### 2. Simulasi Data Tanpa Hardware (Opsional)

```bash
cd scripts/mock-publisher
npm install
npm run demo
```

Mode lain yang tersedia: `npm run escalation` dan `npm run interactive`.

### 3. Firmware ESP32-C3

Buka folder `firmware/` di VS Code dengan ekstensi PlatformIO.

1. Copy `firmware/include/secrets.example.h` menjadi `firmware/include/secrets.h`, lalu isi `WIFI_SSID` dan `WIFI_PASSWORD`.
2. Pilih environment di `platformio.ini`:
   - `esp32c3` untuk membaca sensor MAX30102 dan MPU6050 fisik.
   - `esp32c3_mock` untuk tes Wi-Fi, OLED, dan MQTT tanpa sensor terpasang.
3. Build dan upload (serial monitor `115200`).

### 4. Casing 3D Print

File siap cetak (`.stl`) dan file CAD mentah (`.step`) ada di `hardware/enclosure/`. Detail ukuran dan setting slicer FDM ada di `hardware/enclosure/PRINT_SETTINGS.md`.

## Topik MQTT

Default broker memakai EMQX publik (`broker.emqx.io`, TCP `1883` untuk ESP32 dan WSS `8084` untuk web):

- `asha-its/{device_id}/telemetry` : data BPM, HRV, status gerak, dan level stres tiap 1 detik
- `asha-its/{device_id}/session` : ringkasan recovery delta setelah sesi napas selesai
- `asha-its/{device_id}/command` : perintah dari dashboard (atur PWM, pola napas, trigger manual, kalibrasi)

## Tim

- Umar
- Dzili
- Acha
- Asha
- Azhari
