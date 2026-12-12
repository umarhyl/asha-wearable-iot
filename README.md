# ASHA (Adaptive Stress & Haptic Assistant)

Final Project mata kuliah Internet of Things, Teknologi Informasi ITS.

ASHA adalah prototipe gelang IoT berbasis ESP32-C3 Mini (OLED 0.42") yang membaca BPM dan HRV (RMSSD) lewat sensor MAX30102, lalu menyaring gerakan tubuh pakai MPU6050 supaya kenaikan detak jantung saat jalan atau olahraga tidak dianggap stres. Kalau stres terdeteksi saat posisi diam, dua motor getar koin langsung memandu napas ritmis 4 detik tarik dan 6 detik hembus, sementara datanya dikirim real-time lewat MQTT ke web dashboard.

Catatan: alat ini hanya prototipe pemantau indikator stres dan bantu relaksasi, bukan alat diagnosis medis. 

## Struktur Folder

- `firmware/` : kode ESP32-C3 (PlatformIO / Arduino C++), termasuk versi Wokwi di `firmware/wokwi-web/`
- `web/` : dashboard Next.js (live monitor MQTT WebSocket, kontrol motor getar, riwayat sesi, alert Telegram/Discord)
- `scripts/mock-publisher/` : script Node.js untuk simulasi payload MQTT kalau hardware sedang tidak dicolok
- `hardware/` : desain casing kotak versi M (`enclosure/`: `.3mf`, `.stl`, `.step`, `PRINT_SETTINGS.md`), skema wiring (`wiring/`), dan script CAD (`cad/`)
- `docs/` : tinjauan pustaka dan 52 referensi IEEE (`ASHA_Literature_Review.md`), slide progress, dan video simulasi rangkaian
- `PROJECT_SPEC.md` : spesifikasi lengkap, RAB, dan skenario pengujian

## Dasar Ilmiah Singkat

Rangkuman lengkap 52 jurnal terverifikasi beserta tabel komparasi *related work* ada di `docs/ASHA_Literature_Review.md`. Inti dasar desain yang diterapkan di kode:

- **HRV `RMSSD` dan kalibrasi 30 detik:** `RMSSD` menjadi indikator utama tonus parasimpatis saat stres akut (Kim et al., 2018; Shaffer & Ginsberg, 2017) dan tetap valid pada jendela rekaman ultra-singkat 10-30 detik (Munoz et al., 2015). Baseline default memakai norma dewasa muda (`76 BPM`, `RMSSD 42 ms`, batas `threshold_rmssd` dijaga di `18-50 ms`).
- **Sampling `MAX30102` 100 Hz efektif + interpolasi parabolik:** Sensor disetel `400 Hz` internal dengan `4x` hardware averaging agar output FIFO tepat `100 Hz` (`10 ms/sampel`), lalu puncak detak dihitung dengan interpolasi parabolik sub-sampel dan filter artefak IBI >25% untuk menekan galat kuantisasi `RMSSD` (Mejia-Mejia et al., 2020).
- **Motion Gating (`MPU6050`) dan opsi jari:** Karena `MAX30102` hanya memakai LED merah/IR tanpa LED hijau, artefak gerak di pergelangan lebih tinggi (Maeda et al., 2011); fusi akselerometer 3-sumbu menahan *false alarm* saat berjalan/olahraga (Sevil et al., 2020; Hovsepian et al., 2015).
- **Intervensi mikro haptik 4-6 (0,1 Hz):** Ekspirasi lebih panjang menaikkan respons vagal segera pasca-sesi (Laborde et al., 2022; Bae et al., 2021) dan panduan getar pergelangan lebih tidak mengganggu dibanding suara/layar saat di kelas (Azevedo et al., 2017; Paredes et al., 2018; Miri et al., 2020). Sesi bawaan 90 detik dirancang sebagai intervensi mikro akut (firmware mendukung hingga 5 menit mengacu RCT Balban et al., 2023).
- **MQTT over WebSocket + edge-offline:** MQTT jauh lebih rendah latensi dan overhead dibanding HTTP untuk telemetri 1 Hz (Simanjuntak & Surantha, 2022; Jara Ochoa et al., 2023), sementara seluruh DSP, state machine, OLED 20 FPS, dan PWM haptik tetap jalan lokal di ESP32-C3 saat Wi-Fi putus.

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

Isi dashboard dibagi lewat sidebar kiri (di HP lewat tombol **Menu**):

- **Ringkasan** : gauge BPM dengan zona warna sesuai ambang personal, grafik BPM dan RMSSD, BPM sebelum/sesudah sesi napas, dan sebaran status.
- **Telemetri** : nilai live BPM, RMSSD, status gerak, dan fase napas, plus grafik masing-masing terhadap ambangnya.
- **Kontrol haptik** : kirim intensitas motor (PWM), pola napas `4-6` atau `4-4-4-4`, trigger relaksasi, atau kalibrasi ulang 30 detik. Tombol terkunci selama broker belum tersambung atau gelang offline.
- **Recovery** : tabel dan grafik recovery delta tiap sesi, bisa diekspor ke CSV.
- **Eskalasi** : hitungan waktu stres tinggi dan tombol uji kirim alert. Tombol ini benar-benar mengirim pesan ke Telegram/Discord kalau token sudah diisi.

Kolom **Device** di header menentukan gelang mana yang dipantau (default `asha-01`). Tombol di sebelahnya mengganti batas eskalasi antara 20 detik (mode demo, bawaan) dan 180 detik.

### 2. Simulasi Data Tanpa Hardware (Opsional)

```bash
cd scripts/mock-publisher
npm install
npm run demo
```

Mode lain yang tersedia: `npm run escalation` dan `npm run interactive`. Mock memakai device `asha-01`, sama dengan default dashboard. Untuk device lain, jalankan `node index.js --device=nama-device` lalu isi nama yang sama di kolom **Device** dashboard.

### 3. Firmware ESP32-C3

Buka folder `firmware/` di VS Code dengan ekstensi PlatformIO.

1. Copy `firmware/include/secrets.example.h` menjadi `firmware/include/secrets.h`, lalu isi `WIFI_SSID` dan `WIFI_PASSWORD`.
2. Pilih environment di `platformio.ini`:
   - `esp32c3` untuk membaca sensor MAX30102 dan MPU6050 fisik.
   - `esp32c3_mock` untuk tes Wi-Fi, OLED, dan MQTT tanpa sensor terpasang.
3. Build dan upload (serial monitor `115200`).

### 4. Casing 3D Print

File siap cetak (`.3mf`/`.stl`) dan file CAD mentah (`.step`) ada di `hardware/enclosure/`. Detail ukuran dan setting slicer FDM ada di `hardware/enclosure/PRINT_SETTINGS.md`. Skema wiring dan urutan pasang ada di `hardware/wiring/`.

## Topik MQTT

Default broker memakai EMQX publik (`broker.emqx.io`, TCP `1883` untuk ESP32 dan WSS `8084` untuk web):

- `asha-its/{device_id}/telemetry` : data BPM, HRV, status gerak, dan level stres tiap 1 detik
- `asha-its/{device_id}/session` : ringkasan recovery delta setelah sesi napas selesai
- `asha-its/{device_id}/command` : perintah dari dashboard (atur PWM, pola napas, trigger manual, kalibrasi)

## Tim

- Umar (5027251005)
- Muhammad Syadzili Abdul Muhyi (5027251030)
- Nayla Arsha Adyuta (5027251042)
- Nabila Sharliz Sigit (5027251054)
- Azhari Rahma Putri (5027251114)
