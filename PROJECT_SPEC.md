# ASHA (Adaptive Stress & Haptic Assistant)
## Perangkat Wearable Gelang IoT Adaptif Pendeteksi Indikator Stres Berbasis Sensor Fusion (PPG HRV & Motion Gating) dengan Panduan Relaksasi Haptik Resonant Breathing

| Parameter | Detail Informasi |
| :--- | :--- |
| **Nama Sistem** | ASHA (*Adaptive Stress & Haptic Assistant*) |
| **Mata Kuliah** | Internet of Things (Final Project) |
| **Program Studi** | Teknologi Informasi - Institut Teknologi Sepuluh Nopember (ITS) |
| **Tim Penyusun** | Umar (5027251005), Muhammad Syadzili Abdul Muhyi (5027251030), Nayla Arsha Adyuta (5027251042), Nabila Sharliz Sigit (5027251054), dan Azhari Rahma Putri (5027251114) |
| **Kategori** | Wearable IoT / Personal Wellness & Biometric Telemetry |
| **Platform Utama** | ESP32-C3 Mini (OLED 0.42" Onboard), Sensor Fusion MAX30102 + MPU6050, MQTT over WebSocket, Next.js Full-Stack Dashboard, Casing 3D Print Custom |
| **Batasan Prototipe** | Perangkat pemantau indikator fisiologis stres akut dan alat bantu relaksasi mandiri berbasis pernapasan ritmis (**bukan** perangkat diagnosis atau terapi medis klinis). |

---

## 1. Latar Belakang Masalah dan Urgensi

### 1.1 Permasalahan
Tekanan akademik, tenggat tugas, ujian, hingga presentasi sering memicu lonjakan stres dan kecemasan akut pada mahasiswa. Studi primer terindeks PubMed terhadap 532 mahasiswa sarjana di Indonesia oleh Ramadianto et al. (*BMC Psychiatry*, 2022) mencatat **48,1%** responden mengalami gejala kecemasan (**8,1%** kategori sangat berat) dan **22,2%** mengalami gejala depresi. Di Jawa Timur, studi Nurhidayah & Sari (*Jurnal Kesehatan Tambusai*, Desember 2025) pada 89 mahasiswa tingkat akhir menemukan **87,6%** berada pada tingkat stres sedang hingga berat yang berkorelasi signifikan dengan kualitas tidur buruk (**74,1%**, `p = 0,000`). Temuan serupa juga dicatat Fauziah et al. (*Jurnal Kesehatan Tambusai*, Juni 2026) pada 202 mahasiswa, dengan **81,2%** mengalami stres akademik tinggi dan **78,7%** pada kelompok stres tinggi tersebut mengalami kualitas tidur buruk (**75,2%** secara keseluruhan, `p = 0,031`).

Saat stres akut terjadi, sistem saraf simpatik memicu kenaikan detak jantung (BPM) sekaligus menekan aktivitas parasimpatis yang ditandai penurunan variabilitas detak jantung (*Heart Rate Variability* / HRV, khususnya `RMSSD`; Kim et al., 2018). Namun, sebagian besar mahasiswa baru menyadari kondisi tersebut setelah gejala terasa mengganggu konsentrasi atau memicu kelelahan mental.

### 1.2 Keterbatasan Solusi Saat Ini
- **Ambang batas BPM statis rentan *false alarm*:** Detak jantung istirahat dan HRV setiap individu sangat bervariasi (Can et al., 2019; Mishra et al., 2020), dan BPM juga meningkat alami saat berjalan cepat atau naik tangga. Prototipe dengan ambang BPM statis sering salah menuduh aktivitas fisik biasa sebagai kondisi stres.
- **Sensor GSR mahal dan kurang ergonomis untuk harian:** Modul sensor *Galvanic Skin Response* (GSR) siap pakai di pasaran Indonesia berkisar Rp377.500 hingga Rp445.000 dan memerlukan elektroda di jari/telapak yang mengganggu aktivitas mengetik; sementara pemasangan EDA di pergelangan memiliki kepadatan kelenjar keringat ekrin yang jauh lebih rendah sehingga sinyalnya lemah (van Dooren et al., 2012; Posada-Quintero & Chon, 2020).
- **Bersifat pasif atau sepenuhnya *offline*:** Banyak prototipe *wearable* IoT berbasis ESP32 hanya memantau secara pasif ke cloud tanpa intervensi langsung, sementara prototipe haptik sederhana berjalan *offline* tanpa konektivitas IoT, pencatatan riwayat jangka panjang, maupun evaluasi dampak relaksasi.

### 1.3 Nilai Kebaruan Solusi (ASHA)
ASHA dirancang sebagai solusi *wearable* IoT tertutup (*closed-loop* / JITAI; Nahum-Shani et al., 2018) berbiaya terjangkau (< Rp300.000) melalui empat pilar utama:
1. **Sensor Fusion Murah dan Cerdas (`MAX30102` + `MPU6050`):** Memadukan pembacaan BPM dan HRV (`RMSSD`) dari sensor optik PPG dengan akselerometer 3-sumbu (*Motion Gating*; Sevil et al., 2020; Hovsepian et al., 2015). Kenaikan BPM saat berjalan atau berolahraga disaring otomatis sehingga hanya lonjakan stres saat kondisi diam/duduk yang memicu intervensi.
2. **Kalibrasi *Baseline* 30 Detik dan *Adaptive Personal Threshold*:** Mengacu pada validasi `RMSSD` ultra-singkat 10-30 detik (Munoz et al., 2015) dan norma short-term (Shaffer & Ginsberg, 2017), sistem mempelajari pola fisiologis tiap pemakai melalui kalibrasi awal 30 detik serta tombol belajar adaptif (*user-in-the-loop*; Tazarv et al., 2021, 2023).
3. **Intervensi Mikro Diam-Diam Berbasis Bukti (*Resonant Breathing Haptic* 4-6):** Mengacu pada literatur pernapasan resonansi ~0,1 Hz / 6 napas per menit dengan ekspirasi lebih panjang (Lehrer & Gevirtz, 2014; Bae et al., 2021; Laborde et al., 2022) dan *vibrotactile breath pacer* (Azevedo et al., 2017; Paredes et al., 2018; Miri et al., 2020), dua motor getar koin berdenyut lembut (4 detik tarik, 6 detik hembus) sebagai intervensi mikro akut ramah kelas selama 1-2 menit (dapat diperpanjang hingga 5 menit mengikuti protokol RCT singkat Balban et al., 2023).
4. **Telemetri IoT & Metrik *Recovery Delta*:** Seluruh data BPM, HRV, status aktivitas, dan perubahan nilai fisiologis sebelum vs sesudah sesi relaksasi (*Recovery Delta*; Laborde et al., 2017, 2022) dikirim melalui MQTT over WebSocket ke Web Dashboard sebagai bukti objektif efektivitas intervensi.

---

## 2. Konsep Solusi dan Logika Sistem (*Closed-Loop Core*)

1. **Kalibrasi *Baseline* 30 Detik & *Adaptive Learning Button*:**
   - **Tahan tombol 3 detik:** Pengguna duduk rileks selama 30 detik agar perangkat merekam rata-rata *resting* BPM dan HRV (RMSSD) normalnya, lalu menyimpannya secara persisten di memori internal ESP32-C3 (NVS / `Preferences`).
   - **Tekan singkat tombol:** Memicu mode relaksasi secara manual sekaligus melatih sistem untuk menyesuaikan ambang batas personal (*personal threshold*) pemakai.
2. ***State Machine* & *Motion Gating*:**
   - `CALIBRATING`: Proses kalibrasi *baseline* 30 detik.
   - `CALM`: BPM dan RMSSD berada dalam rentang normal pengguna.
   - `ACTIVE_EXERCISE`: BPM naik **tetapi** magnitudo akselerasi `MPU6050` tinggi -> menahan intervensi haptik (anti *false alarm*). Status ini bertahan **150 detik setelah gerakan terakhir** (masa pemulihan pasca-aktivitas) karena detak jantung butuh waktu untuk turun kembali.
   - `ELEVATED`: Mulai tegang saat posisi tubuh diam/duduk.
   - `HIGH_STRESS`: BPM meningkat dan HRV (RMSSD) turun signifikan melewati *personal threshold* saat diam selama 8 detik berturut-turut -> otomatis memicu `HAPTIC_BREATHING`. Sesi otomatis berikutnya baru boleh dimulai **240 detik** setelah sesi sebelumnya selesai (sesi manual lewat tombol tetap bisa kapan saja).
   - `HAPTIC_BREATHING`: Menjalankan panduan napas haptik *Resonant Breathing* 4-6 (PWM *fade-in* 4 detik untuk tarik napas dan jeda/turun lembut 6 detik untuk hembus napas) selama 1-2 menit. Tekan singkat tombol saat sesi = hentikan sesi (sesi < 10 detik tidak dicatat). Nilai *after* untuk *Recovery Delta* diambil **20 detik setelah sesi selesai** agar getaran motor tidak ikut terbaca.
   - **Gerbang kualitas sinyal PPG:** bila denyut tidak teratur (kontak sensor buruk, gerak, atau cahaya bocor), BPM/RMSSD dianggap tidak valid: OLED menampilkan `READING`, status tetap `CALM`, dan tidak ada intervensi palsu.
   - ***Adaptive threshold* tombol:** tekan singkat saat diam menggeser ambang 20% ke arah bacaan saat itu (BPM minimal baseline + 4, RMSSD maksimal min(0,95 × baseline, 50 ms)).
3. **Layar Mini OLED 0.42" Onboard:** Menampilkan status ringkas (BPM, status `CALM`/`STRESS`/`ACTIVE`, dan indikator fase napas `IN`/`OUT`) langsung di modul mikrokontroler tanpa menambah ketebalan rangkaian.
4. **Web Dashboard Interaktif (MQTT over WebSocket):** Menampilkan grafik *live* BPM dan HRV (RMSSD), garis *Adaptive Personal Threshold*, log episode stres, metrik *Recovery Delta* (BPM & HRV sebelum vs sesudah sesi), kontrol pola/intensitas getar jarak jauh, serta notifikasi eskalasi ke Telegram/Discord bila stres tinggi bertahan > 3 menit.
5. **Mode Operasi Mandiri (*Offline Fallback*):** Seluruh pemrosesan sensor, *motion gating*, tampilan OLED, dan panduan getar **wajib tetap berjalan lokal** di ESP32-C3 meskipun koneksi Wi-Fi/MQTT sedang terputus.

---

## 3. Arsitektur Ringkas (Optimized untuk Sprint 2 Minggu)

Untuk memangkas beban *setup* infrastruktur (tanpa server *backend* terpisah, tanpa Docker, dan tanpa PostgreSQL rumit), sistem mengadopsi arsitektur IoT ramping 3 lapis:

1. **Device / Edge Layer (`firmware/` — ESP32-C3 Mini OLED):** Sampling sinyal optik `MAX30102` (`400 Hz` internal / `4x` hardware avg = **100 Hz FIFO efektif**, pulsa 411 µs 18-bit) dengan AGC arus LED IR otomatis, *band-pass* digital (~0,3-3 Hz), deteksi detak lembah-ke-puncak dengan konfirmasi, titik waktu detak pada tanjakan tercuram untuk akurasi IBI/`RMSSD`, penolakan IBI >25% dari rata-rata 5 IBI terakhir, serta gerbang kualitas sinyal (autokorelasi 8 detik ≥ 0,6 + kecocokan BPM) agar noise tidak pernah dibaca sebagai stres, pembacaan akselerasi `MPU6050` 50 Hz untuk *motion gating*, evaluasi *adaptive threshold* lokal (NVS), kontrol PWM motor getar & OLED 0.42" (20 FPS), serta komunikasi MQTT TCP.
2. **Broker Layer (Public MQTT Broker — EMQX):** Menjembatani komunikasi dua arah berlatensi rendah antara ESP32-C3 (MQTT TCP port `1883`) dan browser Web Dashboard (MQTT over Secure WebSocket / WSS `wss://broker.emqx.io:8084/mqtt`; MQTT jauh lebih ringan dan cepat dibanding HTTP untuk telemetri 1 Hz, Simanjuntak & Surantha, 2022; Jara Ochoa et al., 2023).
3. **Full-Stack Web Layer (`web/` — Next.js + Tailwind CSS):**
   - **Client Side:** Koneksi langsung ke broker MQTT via WebSocket (`mqtt.js`) untuk grafik *real-time* BPM/HRV dan pengiriman perintah remote ke gelang.
   - **Next.js API Routes:** Menyimpan riwayat sesi & *Recovery Delta* ke SQLite / file JSON lokal secara ringan, serta mengirim notifikasi eskalasi langsung via HTTP `fetch` ke **Telegram Bot API** atau **Discord Webhook**.

### Target Struktur Monorepo (Lean Monorepo)
```text
asha-iot/
├── firmware/          # ESP32-C3 (PlatformIO / Arduino C++) — DSP, Sensor Fusion, Haptic, MQTT
├── web/               # Next.js Full-Stack (Dashboard UI + MQTT WebSocket + API Routes SQLite/JSON + Telegram Alert)
├── hardware/          # Pinout, Wiring Notes, BOM/RAB, 3D Enclosure Spec (CAD/STL)
├── docs/              # Tinjauan Pustaka (ASHA_Literature_Review.md), Progress PPT & Video Simulasi
└── PROJECT_SPEC.md    # Dokumen spesifikasi utama ini
```

---

## 4. Kontrak Komunikasi IoT (MQTT / WebSocket)

Gunakan prefix unik tim (misal `asha-its/{device_id}/...`) agar tidak bentrok dengan pengguna lain di broker publik.

- **Topic Telemetry (ESP32 -> Dashboard):** `asha-its/{device_id}/telemetry` *(publish setiap 1 detik)*
```json
{
  "device_id": "asha-01",
  "timestamp": 1732920000,
  "bpm": 96.4,
  "rmssd": 24.8,
  "accel_mag": 0.04,
  "motion_state": "STILL",
  "stress_level": "HIGH_STRESS",
  "personal_threshold_bpm": 92.0,
  "personal_threshold_rmssd": 30.0,
  "haptic_active": true,
  "breath_phase": "INHALE"
}
```
- **Topic Session Result (ESP32 -> Dashboard/API):** `asha-its/{device_id}/session` *(publish saat sesi relaksasi selesai)*
```json
{
  "device_id": "asha-01",
  "session_id": "sess-001",
  "trigger_type": "AUTO",
  "duration_sec": 90,
  "bpm_before": 98.2,
  "bpm_after": 79.5,
  "rmssd_before": 22.4,
  "rmssd_after": 38.1,
  "recovery_delta_bpm": -18.7,
  "recovery_delta_rmssd": 15.7
}
```
- **Topic Debug PPG (ESP32 -> alat analisis, opsional):** `asha-its/{device_id}/ppgdebug` *(publish tiap 1 detik bila `PPG_DEBUG_STREAM = true` di `firmware/include/config.h`)*: 100 sampel IR mentah, arus LED (`amp`), jumlah detak terdeteksi/diterima/ditolak, skor kualitas (`sqi`), dan BPM autokorelasi (`acbpm`). Dipakai untuk mendiagnosis kualitas sinyal pada alat asli; matikan setelah sinyal beres.

- **Topic Command (Dashboard -> ESP32):** `asha-its/{device_id}/command`
```json
{
  "action": "UPDATE_CONFIG",
  "pwm_intensity": 80,
  "breath_pattern": "4-6",
  "trigger_relaxation": false,
  "recalibrate_baseline": false
}
```

---

## 5. Spesifikasi Next.js Full-Stack Dashboard (`web/`)

- **Live Monitor (MQTT over WebSocket):**
  - Kartu status *real-time* (`CALM` / `ACTIVE_EXERCISE` / `ELEVATED` / `HIGH_STRESS` / `CALIBRATING`) + indikator koneksi perangkat (*Online/Offline* berdasarkan *heartbeat/timeout* 5 detik).
  - Grafik *live* BPM & HRV (RMSSD) lengkap dengan garis horizontal *Adaptive Personal Threshold* yang ikut bergeser saat pengguna menekan tombol *adaptive learning*.
- **Recovery Delta Analytics & Persistence (Next.js API Routes + SQLite/JSON):**
  - Endpoint `POST /api/sessions` & `GET /api/sessions` untuk menyimpan dan memuat riwayat sesi relaksasi dari payload topic `session`.
  - Visualisasi perbandingan **BPM & HRV sebelum vs sesudah** sesi napas haptik 4-6 (*Recovery Delta*) beserta tabel riwayat *stress episode* (bisa diekspor ke CSV untuk grafik laporan).
- **Device Control Panel:**
  - Slider intensitas getar PWM (`0-100%`), pilihan pola napas (`4-6` / `4-4-4-4`), tombol *Trigger Relaxation* & *Recalibrate Baseline* yang langsung mem-publish JSON ke topic `command`.
- **Escalation Alert (API Route `POST /api/alert`):**
  - Jika status `HIGH_STRESS` bertahan > 3 menit tanpa penurunan (atau untuk skenario demo > 15-30 detik dengan *demo mode toggle*), frontend/API mengirim pesan peringatan otomatis ke **Telegram Bot API** atau **Discord Webhook** lewat satu HTTP `fetch`.

---

## 6. Rancangan Pinout, Wiring, dan Manajemen Daya

Ketiga perangkat utama (OLED 0.42" onboard, `MAX30102`, dan `MPU6050`) berkomunikasi menggunakan protokol I2C dengan alamat berbeda sehingga dapat digabung paralel pada bus I2C yang sama. Pemilihan pin menghindari *strapping pins* bermasalah (`GPIO 2`, `GPIO 8`, dan `GPIO 9`) agar proses *booting* dan *flashing* firmware stabil.

| Komponen | Alamat / Tipe | Pin Modul | Pin ESP32-C3 Mini OLED | Catatan Teknis |
| :--- | :--- | :--- | :--- | :--- |
| **Layar OLED 0.42" Onboard** | I2C (`0x3C`) | Terintegrasi di board | SDA: `GPIO 5`, SCL: `GPIO 6` | Jalur I2C default board ESP32-C3 OLED 0.42" *(verifikasi pinout spesifik board fisik di Hari 1-2)* |
| **Sensor MAX30102** | I2C (`0x57`) | VIN, GND, SDA, SCL | `3V3`, `GND`, `GPIO 5`, `GPIO 6` | Digabung paralel pada bus I2C yang sama dengan OLED |
| **Sensor GY-521 MPU6050** | I2C (`0x68`) | VCC, GND, SDA, SCL | `3V3`, `GND`, `GPIO 5`, `GPIO 6` | Digabung paralel pada bus I2C yang sama; membaca akselerasi 3-sumbu |
| **2x Motor Getar Koin 3V (Paralel)** | Output PWM via Driver | Basis Transistor NPN | `GPIO 4` (PWM) | Wajib melalui transistor NPN (`2N2222`/`S8050`) + resistor basis 1 kOhm + dioda *flyback* `1N4148` paralel motor; daya motor langsung dari output baterai |
| **Tombol Kalibrasi / Adaptive** | Input Digital | 2 kaki tactile switch | `GPIO 3` dan `GND` | Mode `INPUT_PULLUP` (tekan singkat: pemicu manual & *adaptive learning*; tahan 3 detik: kalibrasi *baseline*) |

### Skema Jalur Daya dan Keselamatan
- Baterai LiPo 3.7V 500mAh dihubungkan ke terminal `B+` dan `B-` modul charger `TP4056` USB-C.
- Terminal `OUT+` `TP4056` dihubungkan melalui saklar geser mini (ON/OFF) ke pin `5V` ESP32-C3 Mini dan suplai positif rangkaian motor getar, sementara `OUT-` terhubung ke `GND` bersama.
- **Prosedur Keselamatan Pengembangan:** Saklar baterai **wajib berada di posisi OFF** setiap kali kabel USB-C dicolokkan langsung ke port ESP32-C3 untuk mengunggah firmware dari laptop guna mencegah bentrok jalur daya.

---

## 7. Gambaran Fisik Alat, Aturan Keputusan PPG, dan Casing 3D Print

### 7.1 Konsep Bentuk dan Aturan Keputusan Cepat Sensor `MAX30102`
- **Bodi Utama Pergelangan:** Gelang pintar (*smart wristband*) ramping hitam *matte* menampung `ESP32-C3 Mini` (OLED 0.42" menghadap atas), tombol fisik samping, `MPU6050`, baterai LiPo 3.7V 500mAh, dan `TP4056` USB-C.
- **Aturan *Fast-Fail* Penempatan `MAX30102` (Berbasis Fisika Optik):**
  - Karena `MAX30102` hanya memiliki LED Merah (`660 nm`) dan Inframerah (`880 nm`) tanpa LED hijau (`525 nm`), penetrasi optiknya lebih dalam dan jauh lebih sensitif terhadap *motion artifact* tendon di pergelangan dibanding smartwatch ber-LED hijau (Maeda et al., 2011).
  - Uji sinyal PPG `MAX30102` di sisi pergelangan bagian dalam (area arteri radialis) selama **maksimal 1-2 jam** setelah *breadboard* menyala.
  - **Jika sinyal stabil:** lanjutkan desain jendela sensor rata di bagian bawah casing gelang dengan tekanan strap rapat.
  - **Jika *noise* tinggi dan BPM/HRV loncat-loncat:** jangan habiskan hari untuk kalibrasi berlarut-larut—**langsung kunci desain cadangan berupa 1 kabel silikon lentur tipis menuju cincin velcro di jari telunjuk** agar data demo dijamin bersih dan akurat.
  - **Hasil uji alat (Desember 2026):** tes ujung jari menghasilkan denyut jelas (~1-2% dari level DC, BPM ~71), sedangkan di pergelangan denyut hampir tidak terlihat (< 0,3%, tidak berirama) walaupun level IR tinggi. Penyebab yang paling mungkin: muka chip `MAX30102` di casing versi M dirancang rata (0 mm) dengan bantalan di dalam lubang plastik, sehingga toleransi kecil membuatnya tenggelam dan ada cahaya bocor lewat dinding lubang. Bila casing dicetak ulang: buat chip menonjol 0,4-0,5 mm, lubang lebih lega dengan dinding miring, dan cetak bantalan dengan filamen hitam. Tanpa cetak ulang, firmware menolak bacaan berkualitas rendah sehingga tidak ada *false alarm*.
- **Aktuator Haptik:** Dua motor getar koin 3V diletakkan pada cerukan tipis di sisi dalam casing agar denyutan lembut langsung terasa di kulit tanpa suara berisik.

### 7.2 Spesifikasi Desain Casing 3D Print (FDM — Cetak di Lab)
- **Dimensi Final CAD:** Casing kotak versi M, rongga dalam `48,5 mm x 44,2 mm`, dimensi luar bodi `52,5 mm x 48,2 mm x 20,7 mm` termasuk bantalan sensor 1 mm (cetak FDM PETG, tersedia di `hardware/enclosure/*.3mf`, `*.stl` dan `*.step`). Tutup geser tanpa baut, tanpa sekat, komponen dilem; celah komponen 0,8 mm per sisi.
- **Material Filamen:** PLA+ hitam *matte* atau PETG hitam.
- **Susunan Bertumpuk (3 Lapisan):**
  - *Lapisan Bawah:* Jendela optik `MAX30102` (atau lubang keluar kabel silikon jari jika pakai cincin), cerukan tipis 2 motor getar koin 3V, dan ruang baterai LiPo 500mAh.
  - *Lapisan Tengah:* Modul `MPU6050`, rangkaian driver transistor NPN motor getar, serta modul charger `TP4056` dengan port USB-C menghadap celah samping.
  - *Lapisan Atas (Tutup):* Dudukan presisi `ESP32-C3 Mini` dengan jendela layar OLED 0.42" dan lubang tombol samping.
- **Toleransi & Mekanik Cetak:**
  - *Clearance* `+0.3 mm` hingga `+0.4 mm` pada bukaan OLED, port USB-C, jendela sensor, dan sambungan tutup.
  - Kupingan strap (*lug*) dengan celah lebar `21 mm` (untuk strap nylon velcro `20 mm`) dan ketebalan palang minimal `3 mm` (*infill* 40-50%, minimal 3 *wall loops*).
  - Tutup casing dikunci dengan 2-4 baut mini M2 untuk kemudahan bongkar-pasang saat *debugging*.
  - **Jadwal Cetak:** Cetak *test-fit* versi 1 wajib dilakukan di **Hari 6-8** (akhir Minggu 1) agar masih ada waktu revisi ukuran pada **Hari 9-11**.

---

## 8. Rencana Anggaran Biaya (RAB) — Prioritas Stok Lokal Surabaya

Seluruh komponen **wajib dibeli di toko lokal Surabaya (EasyWare Electronics, DigiWare Store, atau pengiriman instan)** pada **Hari 1** agar barang sudah siap dirakit di Hari 1-2 tanpa terpotong waktu kirim luar kota.

| No | Nama Komponen | Spesifikasi / Fungsi | Qty | Harga Satuan | Subtotal | Referensi Toko |
| :-: | :--- | :--- | :-: | --: | --: | :--- |
| 1 | ESP32-C3 Mini + OLED 0.42" Onboard | Mikrokontroler RISC-V Wi-Fi/BLE + layar terintegrasi | 1 | Rp61.200 | Rp61.200 | EasyWare Electronics (Surabaya) |
| 2 | Modul Sensor MAX30102 | Sensor optik PPG untuk ekstraksi BPM & HRV (RMSSD) | 1 | Rp24.696 | Rp24.696 | Shopee / Toko Lokal Surabaya |
| 3 | Modul Sensor GY-521 MPU6050 | Akselerometer & giroskop 6-axis untuk *Motion Gating* | 1 | Rp23.350 | Rp23.350 | Toko Lokal Surabaya / Marketplace |
| 4 | Motor Getar Koin 3V (1030 / 1027) | Aktuator haptik panduan napas 4-6 | 2 | Rp13.600 | Rp27.200 | Tokopedia (Surabaya) |
| 5 | Baterai LiPo 3.7V 500mAh | Catu daya nirkabel pipih untuk casing gelang | 1 | Rp49.800 | Rp49.800 | Shopee / Toko Lokal Surabaya |
| 6 | Modul Charger TP4056 USB-C | Pengisi daya & proteksi baterai LiPo | 1 | Rp5.000 | Rp5.000 | Toko Lokal Surabaya / Marketplace |
| 7 | Tali Jam Nylon Velcro 20mm | Strap pergelangan ergonomis & mudah diatur | 1 | Rp45.000 | Rp45.000 | Tokopedia Surabaya / Blibli |
| 8 | Komponen Pasif & Mekanik | Transistor `2N2222`/`S8050`, resistor 1 kOhm, dioda `1N4148`, tombol tactile, saklar geser, kabel AWG 28, baut M2 | 1 paket | Rp15.000 | Rp15.000 | DigiWare Store Surabaya |
| 9 | Casing 3D Print Gelang (PLA+/PETG) | Casing custom FDM hasil cetak laboratorium | 1 set | Rp0 | Rp0 | Fasilitas 3D Printer Lab |
| **TOTAL** | **ESTIMASI RAB PROYEK** | *(estimasi patungan ~Rp50.250 / anggota untuk 5 orang)* | | | **Rp251.246** | *Di bawah batas Rp300.000* |

*Catatan RAB:* Belum termasuk ongkos kirim instan dan alat kerja standar (solder, timah, multimeter, jangka sorong) yang diasumsikan tersedia di lab atau milik pribadi.

---

## 9. Skenario Pengujian dan Demonstrasi (5 Test Cases)

1. **Pengujian Kalibrasi *Baseline* & *Adaptive Threshold*:** Perekaman *baseline* 30 detik pada 2-3 subjek berbeda dalam kondisi rileks untuk memverifikasi perbedaan nilai normal tiap individu, dilanjutkan penekanan tombol manual untuk membuktikan garis *personal threshold* di dashboard ikut beradaptasi.
2. **Pengujian *Motion Gating* (Anti-*False Alarm*):** Skenario pengguna berjalan cepat atau mengayunkan tangan agar BPM meningkat. Sistem harus mengklasifikasikan kondisi sebagai `ACTIVE_EXERCISE` berdasarkan data `MPU6050` dan menahan motor getar agar tidak menyala.
3. **Pengujian Deteksi Stres & Intervensi Haptik 4-6:** Stimulus kognitif mendadak (misal berhitung mundur cepat di bawah tekanan waktu) dalam posisi duduk diam hingga BPM naik dan HRV turun melewati *threshold*, lalu memverifikasi aktivasi otomatis getaran PWM 4 detik tarik - 6 detik hembus serta perubahan tampilan OLED.
4. **Pengujian Telemetri MQTT & Metrik *Recovery Delta*:** Memverifikasi pengiriman data *real-time* ke Web Dashboard serta mencatat perbandingan BPM dan HRV sebelum vs sesudah sesi panduan napas 1-2 menit (*Recovery Delta*).
5. **Pengujian Ketahanan *Offline* & Eskalasi Notifikasi:** Memutus koneksi Wi-Fi untuk membuktikan pembacaan sensor, *motion gating*, dan intervensi getar tetap berjalan lokal, serta menguji pengiriman pesan notifikasi eskalasi ke Telegram/Discord saat simulasi stres tinggi bertahan melewati batas waktu.

---

## 10. Pembagian Peran Tim & Timeline Sprint 2 Minggu (14 Hari)

### 10.1 Pembagian Peran (5 Anggota — Paralel Penuh)
- **Hardware & Power Engineer (1 orang):** Belanja komponen lokal Surabaya (Hari 1), perakitan *breadboard* hingga penyolderan permanen, rangkaian driver transistor 2 motor getar + dioda *flyback*, serta jalur daya LiPo + `TP4056`.
- **3D Mechanical & Validation Engineer (1 orang):** Pengukuran dimensi komponen (jangka sorong), uji kualitas sinyal PPG pergelangan vs jari (Hari 3), desain CAD & cetak 3D *test-fit* (Hari 6-8) + final (Hari 9-11), serta eksekusi 5 skenario uji & pengambilan data laporan.
- **Firmware & DSP Engineer (1 orang):** Pemrograman ESP32-C3 (*filtering* PPG `MAX30102`, kalkulasi BPM & HRV RMSSD, *motion gating* `MPU6050`, *adaptive threshold*, OLED 0.42", PWM napas 4-6, MQTT client, dan *offline fallback*).
- **IoT Comms & Full-Stack API Engineer (1 orang):** Penguncian kontrak JSON MQTT, integrasi MQTT over WebSocket di Next.js, Next.js API Routes (penyimpanan riwayat sesi SQLite/JSON & kalkulasi *Recovery Delta*), serta bot notifikasi Telegram/Discord.
- **Frontend Dashboard & Demo Engineer (1 orang):** Pengembangan UI Next.js + Tailwind CSS (grafik *live* BPM/HRV + garis *threshold*, panel kontrol jarak jauh, tampilan analitik *Recovery Delta*, *error handling* saat perangkat *offline*), plus finalisasi PPT & video demo cadangan.

### 10.2 Timeline Sprint 14 Hari

| Rentang Hari | Hardware & 3D Casing (2 Orang) | Firmware ESP32-C3 (1 Orang) | MQTT, Next.js & Notif (2 Orang) | Target Selesai (*Milestone*) |
| :--- | :--- | :--- | :--- | :--- |
| **Hari 1-2** | Belanja seluruh komponen lokal Surabaya; rakit *breadboard* I2C (`ESP32-C3` + `MAX30102` + `MPU6050`) + tes driver transistor motor getar | Kunci format payload JSON MQTT; buat kerangka kode firmware (sensor, *state machine*, MQTT) | Setup Next.js + Tailwind; koneksi MQTT over WebSocket ke broker publik | Semua komponen di tangan; kontrak MQTT terkunci; UI dasar siap menerima telemetri |
| **Hari 3-5** | Uji sinyal PPG pergelangan vs jari (maks 1-2 jam, langsung kunci posisi final); ukur dimensi komponen & mulai desain CAD 3D casing | Implementasi baca BPM & HRV (`RMSSD`), *motion gating* `MPU6050`, tombol kalibrasi 30 detik + *adaptive threshold*, OLED, dan PWM napas 4-6 | Selesaikan grafik *live* BPM/HRV + garis *personal threshold*, tombol kontrol jarak jauh, dan API simpan riwayat sesi (SQLite/JSON) | *Breadboard* ASHA bisa deteksi stres, *motion gating*, dan getar 4-6 secara lokal |
| **Hari 6-8** | Cetak 3D *test-fit* versi 1 di lab; cek kelonggaran OLED, port USB-C, strap, dan posisi sensor; rakit jalur LiPo + `TP4056` | Integrasi Wi-Fi + MQTT dua arah (`telemetry`, `session`, `command`) + verifikasi *offline fallback* aman | Integrasi *end-to-end* dengan ESP32 asli; selesaikan analitik **Recovery Delta** + bot notif Telegram/Discord | Integrasi *hardware -> MQTT -> dashboard* jalan *live*; casing versi 1 tercetak |
| **Hari 9-11** | Revisi & cetak 3D casing final; penyolderan permanen ringkas; perakitan penuh ke dalam casing gelang | *Tuning* ambang batas sensitivitas `MPU6050` & stabilisasi *filtering* PPG agar minim *false alarm* | Poles tampilan dashboard, *error handling* saat *device offline*, ekspor CSV/data grafik laporan | Perangkat fisik **ASHA** utuh, tertutup rapi di casing, dan berjalan nirkabel |
| **Hari 12-14** | Eksekusi 5 skenario pengujian (ambil data *Recovery Delta* 2-3 subjek) + jaga baterai penuh untuk demo | *Bug fixing* terakhir & siapkan tombol cadangan (trigger manual lokal) jika Wi-Fi ruang sidang bermasalah | Finalisasi laporan akhir, slide PPT presentasi, dan rekam video demo cadangan | Laporan, PPT, video cadangan, dan prototipe ASHA 100% siap demo |

---

## 11. Catatan Pengembangan & Pengujian di Alat Asli

- **Tanpa mock/simulasi:** mode `MOCK_SENSORS`, simulasi Wokwi, dan *mock publisher* sudah dihapus. Semua pengujian memakai gelang asli (environment PlatformIO `esp32c3`) yang mengirim telemetri ke broker MQTT.
- **Diagnosis sinyal PPG lewat MQTT:** aktifkan `PPG_DEBUG_STREAM` di `firmware/include/config.h`, lalu rekam topic `asha-its/{device_id}/ppgdebug`. Sampel IR mentah ini bisa diputar ulang ke `SensorManager::processIrSample()` yang dikompilasi di laptop (dengan *stub* `Arduino.h`/`MAX30105.h`) untuk menguji perubahan algoritme tanpa upload berulang.
- **Validasi algoritme PPG:** diuji dengan rekaman asli (pergelangan & jari) dan sinyal tiruan berbentuk nadi realistis (tenang 72 BPM, stres 95 BPM/RMSSD 15, santai 60 BPM, 110 BPM, sinyal sangat lemah). Galat BPM ≤ 1,6 dan galat RMSSD 3,5-17 ms pada sinyal yang lolos gerbang kualitas; rekaman pergelangan berkualitas buruk ditolak 100%.
