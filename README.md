# ASHA (Adaptive Stress & Haptic Assistant)

![Next.js](https://img.shields.io/badge/Next.js-15-000000?logo=nextdotjs&logoColor=white)
![TypeScript](https://img.shields.io/badge/TypeScript-5-3178C6?logo=typescript&logoColor=white)
![Tailwind CSS](https://img.shields.io/badge/Tailwind_CSS-3-06B6D4?logo=tailwindcss&logoColor=white)
![ESP32-C3](https://img.shields.io/badge/ESP32--C3-RISC--V-E7352C)
![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32--C3-FF7F00?logo=platformio&logoColor=white)
![MQTT](https://img.shields.io/badge/MQTT-over_WebSocket-660066?logo=mqtt&logoColor=white)

Final Project mata kuliah Internet of Things, Teknologi Informasi ITS.

ASHA adalah prototipe gelang IoT berbasis ESP32-C3 Mini (OLED 0.42") yang membaca BPM dan HRV (RMSSD) lewat sensor MAX30102, lalu menyaring gerakan tubuh pakai MPU6050 supaya kenaikan detak jantung saat jalan atau olahraga tidak dianggap stres. Kalau stres terdeteksi saat posisi diam, dua motor getar koin langsung memandu napas ritmis 4 detik tarik dan 6 detik hembus, sementara datanya dikirim real-time lewat MQTT ke web dashboard.

Catatan: alat ini hanya prototipe pemantau indikator stres dan bantu relaksasi, bukan alat diagnosis medis.

![Dashboard ASHA](docs/images/dashboard-overview.png)

## Struktur Folder

- `firmware/` : kode ESP32-C3 Mini OLED (PlatformIO, C++), langsung membaca sensor asli (tanpa mode mock/simulasi)
- `web/` : dashboard Next.js (live monitor MQTT WebSocket, kontrol motor getar, riwayat sesi, alert Telegram/Discord)
- `hardware/` : desain casing kotak versi M (`enclosure/`: `.3mf`, `.stl`, `.step`, `PRINT_SETTINGS.md`), skema wiring (`wiring/`), dan script CAD (`cad/`)
- `docs/` : tinjauan pustaka dan 52 referensi IEEE (`ASHA_Literature_Review.md`), slide progress, video simulasi rangkaian, dan tangkapan layar dashboard (`images/`)
- `PROJECT_SPEC.md` : spesifikasi lengkap, RAB, dan skenario pengujian

## Arsitektur Sistem

Tiga lapis: edge (ESP32-C3, tetap jalan saat Wi-Fi putus), broker MQTT publik, dan dashboard Next.js full-stack.

```mermaid
flowchart LR
    subgraph Edge["Edge · ESP32-C3 Mini OLED"]
        MAX[MAX30102 PPG<br/>100 Hz efektif] --> DSP[DSP<br/>deteksi puncak + interpolasi<br/>RMSSD · tolak IBI artefak]
        MPU[MPU6050 accel<br/>50 Hz] --> SM
        DSP --> SM[State machine<br/>adaptive threshold · NVS]
        SM --> HAP[2x motor koin<br/>PWM napas 4-6]
        SM --> OLED[OLED 0.42<br/>20 FPS]
    end

    SM -->|telemetry · session| MQ[(MQTT broker<br/>broker.emqx.io)]
    MQ -->|command| SM
    MQ <-->|WSS 8084| WEB[Next.js dashboard<br/>mqtt.js]
    WEB --> API[API routes<br/>/api/sessions · /api/alert]
    API --> STORE[(sessions.json)]
    API --> NOTIF[Telegram / Discord]
```

State machine yang menentukan kapan intervensi haptik boleh menyala:

```mermaid
stateDiagram-v2
    [*] --> CALM
    CALM --> CALIBRATING: tahan tombol 3 s / perintah remote
    CALIBRATING --> CALM: 30 s baseline selesai
    CALM --> ACTIVE_EXERCISE: accel ≥ 0.25 g
    ELEVATED --> ACTIVE_EXERCISE: accel ≥ 0.25 g
    HIGH_STRESS --> ACTIVE_EXERCISE: accel ≥ 0.25 g
    ACTIVE_EXERCISE --> CALM: diam & sinyal valid, evaluasi ulang
    CALM --> ELEVATED: BPM naik / RMSSD turun
    ELEVATED --> HIGH_STRESS: BPM ≥ ambang DAN RMSSD ≤ ambang
    ELEVATED --> CALM: kembali normal
    HIGH_STRESS --> CALM: kembali normal
    HIGH_STRESS --> HAPTIC_BREATHING: BPM & RMSSD lewat ambang 8 s berturut-turut
    CALM --> HAPTIC_BREATHING: tombol singkat / perintah remote
    HAPTIC_BREATHING --> CALM: sesi selesai / tombol singkat
    note right of CALM
        ppgValid = false (sinyal buruk)
        → tetap CALM, OLED "READING"
    end note
```

## Dasar Ilmiah Singkat

Rangkuman lengkap 52 jurnal terverifikasi beserta tabel komparasi *related work* ada di `docs/ASHA_Literature_Review.md`. Inti dasar desain yang diterapkan di kode:

- **HRV `RMSSD` dan kalibrasi 30 detik:** `RMSSD` menjadi indikator utama tonus parasimpatis saat stres akut (Kim et al., 2018; Shaffer & Ginsberg, 2017) dan tetap valid pada jendela rekaman ultra-singkat 10-30 detik (Munoz et al., 2015). Baseline default memakai norma dewasa muda (`76 BPM`, `RMSSD 42 ms`, batas `threshold_rmssd` dijaga di `18-50 ms`).
- **Sampling `MAX30102` 100 Hz efektif + pemrosesan untuk pergelangan:** Sensor disetel `400 Hz` internal dengan `4x` hardware averaging agar output FIFO tepat `100 Hz` (`10 ms/sampel`), pulsa 411 µs (18-bit), dan arus LED IR tetap di `0x50` (merah dibuat redup, hanya sebagai indikator). Sinyal IR di-inversi (puncak darah menyerap lebih banyak cahaya), lalu komponen DC dibuang dengan high-pass IIR satu kutub dan dihaluskan dengan rata-rata bergerak 4 sampel. Detak dideteksi dari puncak lokal yang melewati ambang adaptif (`0,40 ×` envelope), dan waktu puncak diperhalus dengan interpolasi parabolik sub-sampel (Mejia-Mejia et al., 2020). IBI hanya diterima pada rentang `330-1500 ms`; IBI yang menyimpang >25% dari IBI sebelumnya ditolak sebagai artefak, dan 3 penolakan berturut-turut dianggap perubahan ritme nyata.
- **Validasi sinyal sederhana:** BPM/RMSSD baru dianggap sah setelah terkumpul minimal 4 IBI. Kalau tidak ada detak valid selama `3,5 detik`, atau sensor tidak menempel kulit (IR di bawah `30000`), `ppgValid` menjadi `false`: OLED menampilkan `READING` (menempel) atau `NO SKIN` (lepas), status tetap `CALM`, dan motor tidak bergetar.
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

<p align="center">
  <img src="hardware/wiring/asha_wiring_2_schematic.png" width="640" alt="Skema wiring ASHA">
</p>

Skema wiring lengkap (penempatan komponen, skema, dan checklist pasang) ada di `hardware/wiring/` (`asha_wiring_guide.pdf`).

## Casing 3D Print

Casing kotak versi M, cetak FDM PETG/PLA+, tutup geser tanpa baut. Dimensi luar `52,5 mm x 48,2 mm x 20,7 mm` dengan rongga dalam `48,5 mm x 44,2 mm`.

<p align="center">
  <img src="hardware/enclosure/images/asha_case_body_top.png" width="420" alt="Casing ASHA tampak atas">
  <img src="hardware/enclosure/images/asha_component_layout.png" width="420" alt="Tata letak komponen di dalam casing">
</p>

File siap cetak (`.3mf`/`.stl`) dan file CAD mentah (`.step`) ada di `hardware/enclosure/`. Detail ukuran dan setting slicer FDM ada di `hardware/enclosure/PRINT_SETTINGS.md`.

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

| Telemetri | Kontrol haptik | Recovery delta |
| :---: | :---: | :---: |
| ![Telemetri](docs/images/dashboard-telemetry.png) | ![Kontrol](docs/images/dashboard-control.png) | ![Recovery](docs/images/dashboard-recovery.png) |

### 2. Firmware ESP32-C3

Buka folder `firmware/` di VS Code dengan ekstensi PlatformIO.

1. Copy `firmware/include/secrets.example.h` menjadi `firmware/include/secrets.h`, lalu isi `WIFI_SSID` dan `WIFI_PASSWORD`.
2. Build dan upload environment `esp32c3` (serial monitor `115200`).

## Topik MQTT

Default broker memakai EMQX publik (`broker.emqx.io`, TCP `1883` untuk ESP32 dan WSS `8084` untuk web):

- `asha-its/{device_id}/telemetry` : data BPM, HRV, status gerak, dan level stres tiap 1 detik
- `asha-its/{device_id}/session` : ringkasan recovery delta setelah sesi napas selesai
- `asha-its/{device_id}/command` : perintah dari dashboard (atur PWM, pola napas, trigger manual, kalibrasi)

Tidak ada topic debug terpisah. Diagnosa sinyal PPG memakai log Serial `115200` (baris `[PPG] ir=… env=… ibiCnt=… valid=… bpm=…`).

## Kalau BPM Tidak Muncul (OLED `READING` / `NO SKIN`)

- **`NO SKIN`** berarti sensor belum mendeteksi kulit (IR di bawah `30000`). Tempelkan kaca sensor langsung ke kulit.
- **`READING`** berarti sensor menempel, tetapi BPM belum terkunci: butuh minimal 4 IBI valid, dan kalau tidak ada detak selama 3,5 detik nilainya kembali `READING`.

Urutan pengecekan:

1. **Tes ujung jari:** tempelkan ujung jari telunjuk ke sensor 30 detik. Kalau BPM muncul, modul dan wiring sehat; masalahnya di kontak sensor dengan pergelangan.
2. **Kontak di pergelangan:** kaca sensor harus menyentuh kulit langsung (tanpa lem/plastik di depannya), tali dikencangkan, coba sisi telapak ~2-3 jari di atas lipatan tangan atau sisi atas pergelangan.
3. **Lihat log Serial:** buka serial monitor `115200`. Baris `[PPG] ir=… env=… ibiCnt=… valid=… bpm=…` menunjukkan level IR, envelope sinyal, jumlah IBI terkumpul, dan BPM hasil hitung. `ibiCnt` yang mandek menandakan detak tidak terdeteksi.
4. Setelah BPM stabil, **kalibrasi ulang** (tahan tombol 3 detik sambil duduk diam).

## Tim

- Umar (5027251005)
- Muhammad Syadzili Abdul Muhyi (5027251030)
- Nayla Arsha Adyuta (5027251042)
- Nabila Sharliz Sigit (5027251054)
- Azhari Rahma Putri (5027251114)
