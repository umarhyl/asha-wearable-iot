# Landasan Teori, Tinjauan Pustaka, dan Daftar Referensi ASHA

**Ringkasan:** Dokumen ini merangkum 52 publikasi ilmiah (jurnal PubMed/Scopus, IEEE, ACM, MDPI, dan SINTA) yang menjadi landasan perancangan ASHA (Adaptive Stress & Haptic Assistant), mencakup prevalensi stres mahasiswa Indonesia, pemilihan HRV (`RMSSD`) ultra-singkat, sensor fusion `MAX30102 + MPU6050`, intervensi napas haptik 4-6 (0,1 Hz), personalisasi baseline adaptif, serta arsitektur edge-offline MQTT over WebSocket.

---

## 1. Prevalensi Stres Mahasiswa & Dasar Fisiologis HRV (`RMSSD`)

### 1.1 Bukti Prevalensi Stres & Kecemasan Mahasiswa (Indonesia & Global)
- **Ramadianto et al. (2022)** ([DOI: 10.1186/s12888-022-03745-1](https://doi.org/10.1186/s12888-022-03745-1)) meneliti `n = 532` mahasiswa sarjana di Indonesia menggunakan instrumen DASS dan menemukan **48,1%** mengalami gejala kecemasan (**8,1%** kategori sangat berat) serta **22,2%** mengalami gejala depresi. Ini menjadi data primer Indonesia terkuat (terindeks PubMed / Q1) untuk menunjukkan hampir separuh mahasiswa rentan terhadap kecemasan akut.
- **Nurhidayah & Sari (2025)** (*Jurnal Kesehatan Tambusai*, Vol. 6, No. 4, Des 2025, pp. 15803-15812) meneliti `n = 89` mahasiswa tingkat akhir di Jawa Timur (Universitas Muhammadiyah Gresik) dengan skala PSS dan PSQI: **57,3%** mengalami stres sedang dan **30,3%** stres berat (total **87,6%** stres sedang-berat), dengan **74,1%** memiliki kualitas tidur buruk hingga sangat buruk (`p = 0,000 < 0,05`).
- **Fauziah et al. (2026)** ([DOI: 10.31004/jkt.v7i2.56654](https://doi.org/10.31004/jkt.v7i2.56654)) pada `n = 202` mahasiswa aktif mencatat **81,2%** berada pada tingkat stres akademik tinggi, dan **78,7%** di antaranya mengalami kualitas tidur buruk (`75,2%` secara keseluruhan, `p = 0,031`).
- Di tingkat global, tinjauan payung (*umbrella review*) oleh **Tan et al. (2023)** ([DOI: 10.1016/j.jadr.2023.100658](https://doi.org/10.1016/j.jadr.2023.100658)) dan meta-analisis **Hazell et al. (2023)** ([DOI: 10.1186/s12888-023-04645-8](https://doi.org/10.1186/s12888-023-04645-8)) mengonfirmasi bahwa kecemasan pada mahasiswa perguruan tinggi merupakan fenomena meluas lintas negara.

### 1.2 Mengapa ASHA Memakai HRV Time-Domain `RMSSD` dan Jendela Kalibrasi 30 Detik
- **Standar Definisi Internasional:** **Task Force of the ESC & NASPE (1996)** ([DOI: 10.1161/01.CIR.93.5.1043](https://doi.org/10.1161/01.CIR.93.5.1043)) menetapkan metrik *time-domain* `RMSSD` (*Root Mean Square of Successive Differences* antar-interval detak jantung) sebagai standar pengukuran variabilitas detak jantung jangka pendek.
- **Biomarker Parasimpatis & Stres Akut:** Meta-analisis **Kim et al. (2018)** ([DOI: 10.30773/pi.2017.08.17](https://doi.org/10.30773/pi.2017.08.17)) menyimpulkan bahwa stres psikologis secara konsisten ditandai oleh penurunan aktivitas parasimpatis (penurunan `RMSSD` dan daya frekuensi tinggi `HF`) bersamaan dengan dominasi simpatis (kenaikan denyut jantung / BPM). Hal ini memvalidasi langsung aturan `HIGH_STRESS` pada firmware ASHA (`BPM >= threshold_bpm` DAN `RMSSD <= threshold_rmssd`).
- **Ringan untuk Mikrokontroler & Tahan Tren Lambat:** **Shaffer & Ginsberg (2017)** ([DOI: 10.3389/fpubh.2017.00258](https://doi.org/10.3389/fpubh.2017.00258)) dan **Laborde, Mosley, & Thayer (2017)** ([DOI: 10.3389/fpsyg.2017.00213](https://doi.org/10.3389/fpsyg.2017.00213)) menegaskan bahwa `RMSSD` adalah metrik *time-domain* utama untuk mengestimasi tonus vagal (parasimpatis), relatif tahan terhadap fluktuasi tren lambat, dan jauh lebih efisien secara komputasi dibandingkan analisis spektral FFT (`LF/HF`) sehingga ideal dijalankan real-time di ESP32-C3.
- **Justifikasi Kalibrasi 30 Detik (Ultra-Short-Term):** **Munoz et al. (2015)** ([DOI: 10.1371/journal.pone.0138921](https://doi.org/10.1371/journal.pone.0138921)) memvalidasi rekaman ultra-singkat (`10 detik`, `30 detik`, dan `120 detik`) terhadap rekaman standar dan membuktikan bahwa `RMSSD` tetap menghasilkan estimasi yang valid pada jendela **30 detik**. Ini secara langsung menopang durasi `CALIBRATION_DURATION_MS = 30000` pada ASHA tanpa memaksa pengguna menunggu 5 menit seperti protokol EKG klinis.

---

## 2. Validasi PPG (`MAX30102`), Pergelangan vs Jari, dan *Motion Gating* (`MPU6050`)

### 2.1 Validasi PRV Berbasis PPG terhadap HRV EKG
- Tinjauan sistematis **Schafer & Vagedes (2013)** ([DOI: 10.1016/j.ijcard.2012.03.119](https://doi.org/10.1016/j.ijcard.2012.03.119)), **Georgiou et al. (2018)** ([DOI: 10.2478/folmed-2018-0012](https://doi.org/10.2478/folmed-2018-0012)), dan **Mejia-Mejia et al. (2020)** ([DOI: 10.1088/1361-6579/ab998c](https://doi.org/10.1088/1361-6579/ab998c)) menunjukkan bahwa *Pulse Rate Variability* (PRV) dari PPG memiliki kesesuaian sangat baik hingga sangat tinggi dengan HRV EKG **saat tubuh dalam kondisi diam/istirahat**.
- Namun, **Pinheiro et al. (2016)** ([DOI: 10.1109/EMBC.2016.7591347](https://doi.org/10.1109/EMBC.2016.7591347)) dan **Georgiou et al. (2018)** membuktikan bahwa akurasi PRV (khususnya `RMSSD`) **menurun tajam saat terjadi aktivitas fisik atau gerakan tangan** akibat *motion artifact* dan fluktuasi *Pulse Transit Time* (PTT).

### 2.2 Fisika Optik `MAX30102`: Mengapa Pergelangan Lebih Sulit daripada Ujung Jari
- **Maeda, Sekine, & Tamura (2011a, 2011b)** ([DOI: 10.1007/s10916-010-9505-0](https://doi.org/10.1007/s10916-010-9505-0) dan [DOI: 10.1007/s10916-010-9506-z](https://doi.org/10.1007/s10916-010-9506-z)) menjelaskan bahwa smartwatch komersial memakai **LED hijau (~525-530 nm)** di pergelangan karena penetrasi dangkal ke mikrovaskular dermis menghasilkan rasio sinyal AC/DC tinggi dan jauh lebih tahan terhadap artefak gerak.
- Sebaliknya, modul murah **`MAX30102` hanya memiliki LED Merah (660 nm) dan Inframerah (880 nm)** tanpa LED hijau. Cahaya inframerah menembus jaringan lebih dalam hingga tendon dan vena pergelangan sehingga rasio AC/DC rendah dan sangat rentan terhadap pergeseran kulit/tendon.
- Dalam berbagai studi validasi prototipe `MAX30102` (2021-2024), penempatan di ujung jari saat diam mencapai akurasi detak jantung **95,8%-98,8%** (`MAPE ~1,8%-2,3%`), sedangkan di pergelangan tanpa stabilisasi mekanis ketat dan penyaringan gerak turun hingga sekitar **~85%** (dengan lonjakan error >30 BPM saat tangan bergerak aktif).
- **Implikasi pada Desain ASHA:** Temuan fisika optik ini menjadi dasar dua keputusan desain di ASHA: (1) aturan *Fast-Fail* pengujian pergelangan vs opsi cincin jari pada `MAX30102`, dan (2) penggabungan `MPU6050` untuk menyaring segmen gerak.

### 2.3 Sensor Fusion PPG + Akselerometer 3-Sumbu (*Motion Gating*)
- **Sevil et al. (2020)** (*Signals*, [DOI: 10.3390/signals1020011](https://doi.org/10.3390/signals1020011)) menggabungkan sinyal gelang PPG/BVP dengan akselerometer 3-sumbu dan berhasil memisahkan aktivitas fisik dari stres psikologis akut dengan akurasi deteksi aktivitas fisik **99,3%**, deteksi stres psikologis akut **92,7%**, serta klasifikasi simultan **89,9%**.
- **Hovsepian et al. (2015)** (*cStress*, ACM UbiComp, [DOI: 10.1145/2750858.2807526](https://doi.org/10.1145/2750858.2807526)) membuktikan bahwa penggunaan filter aktivitas fisik berbasis akselerometer mampu menahan *false alarm* dari olahraga/jalan kaki, mencapai **recall 89%** dengan **false positive rate hanya 5%** pada uji laboratorium (dan **72%** akurasi pada uji lapangan).
- **Wu et al. (2015)** (IEEE EMBC, [DOI: 10.1109/EMBC.2015.7318686](https://doi.org/10.1109/EMBC.2015.7318686)) mencatat akurasi klasifikasi stres **85,7%** saat menggabungkan fitur HRV dan akselerometer.
- Untuk perbandingan metode komputasi berat, **Zhang, Pi, & Liu (2015)** (TROIKA, [DOI: 10.1109/TBME.2014.2359372](https://doi.org/10.1109/TBME.2014.2359372)) berhasil merekonstruksi BPM saat lari treadmill 15 km/jam (`MAE 2,34 BPM`), tetapi algoritma *sparse spectrum* tersebut terlalu berat untuk ESP32-C3 dan tidak memulihkan presisi milidetik untuk `RMSSD`. Oleh karena itu, pendekatan **Motion Gating** ringan (`accel_mag >= 0,25 g` -> state `ACTIVE_EXERCISE`, tahan deteksi stres) di ASHA jauh lebih tepat guna untuk mikrokontroler berdaya rendah.

---

## 3. Intervensi *Resonant Breathing* (0,1 Hz / Pola 4-6) & Haptik Pergelangan

### 3.1 Dasar Fisiologis Pernapasan Resonansi (~0,1 Hz, 6 Napas/Menit) & Rasio 4-6
- **Lehrer & Gevirtz (2014)** ([DOI: 10.3389/fpsyg.2014.00756](https://doi.org/10.3389/fpsyg.2014.00756)) dan tinjauan sistematis **Zaccaro et al. (2018)** ([DOI: 10.3389/fnhum.2018.00353](https://doi.org/10.3389/fnhum.2018.00353)) menjelaskan mekanisme *Resonant Frequency Breathing* di sekitar **0,1 Hz (6 siklus napas per menit)**: frekuensi ini menyinkronkan *Respiratory Sinus Arrhythmia* (RSA) dengan refleks baroreseptor sehingga memaksimalkan amplitudo HRV dan mengaktifkan saraf vagus (parasimpatis).
- Meta-analisis **Lehrer et al. (2020)** ([DOI: 10.1007/s10484-020-09466-z](https://doi.org/10.1007/s10484-020-09466-z)) mengonfirmasi perbaikan signifikan pada regulasi emosi, stres, dan kecemasan melalui *HRV biofeedback*.
- Meta-analisis **Laborde et al. (2022)** (*Neuroscience & Biobehavioral Reviews*, [DOI: 10.1016/j.neubiorev.2022.104711](https://doi.org/10.1016/j.neubiorev.2022.104711)) membuktikan peningkatan signifikan `RMSSD` **segera setelah satu sesi** pernapasan lambat (**Hedges' `g = 0,140`**, 95% CI `[0,030; 0,240]`, `I^2 = 0%`).
- Meta-analisis RCT **Fincham et al. (2023)** (*Scientific Reports*, [DOI: 10.1038/s41598-022-27247-y](https://doi.org/10.1038/s41598-022-27247-y)) menunjukkan penurunan signifikan stres subjektif akibat latihan napas dibandingkan kontrol (**Hedges' `g = -0,35`**).
- **Mengapa Ekspirasi Lebih Panjang (`4 detik tarik : 6 detik hembus` = 10 detik/siklus = 0,1 Hz):**
  - **Van Diest et al. (2014)** ([DOI: 10.1007/s10484-014-9253-x](https://doi.org/10.1007/s10484-014-9253-x)) dan **Bae et al. (2021)** (*Psychophysiology*, [DOI: 10.1111/psyp.13905](https://doi.org/10.1111/psyp.13905)) menemukan bahwa memperpanjang rasio ekspirasi terhadap inspirasi meningkatkan `HF-HRV`, `RMSSD`, dan rasa relaksasi tanpa mengubah frekuensi napas total.
  - Uji klinis acak **Balban et al. (2023)** (*Cell Reports Medicine*, [DOI: 10.1016/j.xcrm.2022.100895](https://doi.org/10.1016/j.xcrm.2022.100895)) dengan latihan singkat 5 menit/hari menunjukkan pernapasan berfokus ekspirasi panjang (*cyclic sighing*) menghasilkan peningkatan suasana hati dan penurunan laju napas istirahat yang signifikan dibanding meditasi mindfulness (`p < 0,05`).

### 3.2 Bukti Efektivitas Panduan Napas Haptik/Getar Diam-Diam di Pergelangan
- **Miri et al. (2020)** (ACM CHI '20, [DOI: 10.1145/3313831.3376757](https://doi.org/10.1145/3313831.3376757)) merancang dan mengevaluasi *Personalizable, Inconspicuous Vibrotactile (PIV) Breathing Pacer*, membuktikan bahwa pola getar personal yang tidak mencolok efektif membantu regulasi emosi/kecemasan secara langsung tanpa perlu melihat layar.
- **Azevedo et al. (2017)** (*Scientific Reports*, [DOI: 10.1038/s41598-017-02274-2](https://doi.org/10.1038/s41598-017-02274-2)) menguji gelang haptik **doppel** pada kondisi stres antisipasi pidato publik: kelompok dengan denyutan getar lambat di pergelangan mengalami kenaikan respons konduktansi kulit (SCR) yang jauh lebih rendah dan skor kecemasan subjektif (STAI) lebih rendah secara signifikan dibanding kelompok kontrol.
- **Paredes et al. (2018)** (ACM IMWUT, [DOI: 10.1145/3191760](https://doi.org/10.1145/3191760)) membandingkan panduan napas getar vs suara saat pengguna melakukan tugas kognitif paralel: **19 dari 24 peserta (79,2%) memilih getaran haptik** karena jauh lebih tidak mengganggu fokus dan lebih alami digunakan sambil beraktivitas (sangat relevan dengan kondisi mahasiswa di kelas/ujian).
- **Costa et al. (2016)** (*EmotionCheck*, ACM UbiComp, [DOI: 10.1145/2971648.2971752](https://doi.org/10.1145/2971648.2971752)) pada `N = 67` partisipan serta **Choi & Ishii (2020)** (*ambienBeat*, ACM TEI, [DOI: 10.1145/3374920.3374938](https://doi.org/10.1145/3374920.3374938)) dan tinjauan **Yu et al. (2018)** ([DOI: 10.3389/fict.2018.00023](https://doi.org/10.3389/fict.2018.00023)) makin menguatkan bahwa umpan balik taktil pergelangan efektif menenangkan kecemasan tanpa menambah beban kognitif visual.

---

## 4. Kalibrasi Baseline Personal, *Adaptive Threshold*, JITAI, & Alasan Tanpa GSR

### 4.1 Mengapa Ambang Statis Gagal & Perlu Kalibrasi Personal
- **Schmidt et al. (2018)** (Dataset benchmark **WESAD**, ACM ICMI, [DOI: 10.1145/3242969.3242985](https://doi.org/10.1145/3242969.3242985)), **Can, Arnrich, & Ersoy (2019)** (*Journal of Biomedical Informatics*, [DOI: 10.1016/j.jbi.2019.103139](https://doi.org/10.1016/j.jbi.2019.103139)), dan studi skala besar **Smets et al. (2018)** (*npj Digital Medicine*, `>1.000` partisipan, [DOI: 10.1038/s41746-018-0074-9](https://doi.org/10.1038/s41746-018-0074-9)) menunjukkan variasi fisiologis antar-individu yang sangat besar pada BPM istirahat dan HRV.
- **Mishra et al. (2020a, 2020b)** ([DOI: 10.1145/3361562](https://doi.org/10.1145/3361562); [DOI: 10.1145/3432220](https://doi.org/10.1145/3432220)) dan tinjauan sistematis **Vos et al. (2023)** ([DOI: 10.1016/j.ijmedinf.2023.105026](https://doi.org/10.1016/j.ijmedinf.2023.105026)) menegaskan bahwa model atau ambang batas umum (*person-independent*) rentan gagal ketika diterapkan pada pengguna baru yang belum dikalibrasi. Hal ini langsung menjustifikasi kalibrasi baseline personal 30 detik yang disimpan di NVS ESP32-C3 pada ASHA.

### 4.2 Kerangka *Closed-Loop* (JITAI), Tombol *User-in-the-Loop*, dan *Recovery Delta*
- **Nahum-Shani et al. (2018)** ([DOI: 10.1007/s12160-016-9830-8](https://doi.org/10.1007/s12160-016-9830-8)) merumuskan kerangka **Just-in-Time Adaptive Intervention (JITAI)** yang memicu dukungan tepat waktu berdasarkan perubahan kondisi internal/kontekstual secara real-time, dengan preseden uji klinis wearable stres pada **Battalio et al. (2021)** (*Sense2Stop*, [DOI: 10.1016/j.cct.2021.106534](https://doi.org/10.1016/j.cct.2021.106534)).
- **Tazarv et al. (2021, 2023)** (IEEE EMBC, [DOI: 10.1109/EMBC46164.2021.9630224](https://doi.org/10.1109/EMBC46164.2021.9630224); ACM, [DOI: 10.1145/3580252.3586979](https://doi.org/10.1145/3580252.3586979)) membuktikan bahwa penggabungan sensor PPG berbiaya rendah dengan umpan balik *self-report* pengguna (*human-in-the-loop*) secara efektif mempersonalisasi deteksi stres harian (bahkan menekan kebutuhan kueri pengguna hingga **88%** dibanding sampling acak). Konsep ini sejalan dengan **tombol adaptif fisik** pada ASHA: saat pengguna menekan tombol ketika merasa cemas, perangkat langsung memulai relaksasi sambil menggeser `personal_threshold` secara bertahap.
- **Metrik *Recovery Delta*:** Evaluasi selisih `BPM` dan `RMSSD` sebelum vs sesudah sesi (`recovery_delta_bpm`, `recovery_delta_rmssd`) sejalan dengan rekomendasi pelaporan psikofisiologi **Laborde et al. (2017, 2022)** untuk membuktikan secara objektif pemulihan tonus vagal pasca-intervensi.

### 4.3 Mengapa ASHA Tidak Menggunakan Sensor GSR/EDA
- **van Dooren, de Vries, & Janssen (2012)** (*Physiology & Behavior*, [DOI: 10.1016/j.physbeh.2012.01.020](https://doi.org/10.1016/j.physbeh.2012.01.020)) membandingkan keringat emosional di **16 lokasi anatomi tubuh** dan menunjukkan bahwa kepadatan kelenjar keringat ekrin di pergelangan jauh lebih rendah dibanding telapak tangan/jari, sehingga sinyal EDA pergelangan jauh lebih lemah.
- **Posada-Quintero & Chon (2020)** (*Sensors*, [DOI: 10.3390/s20020479](https://doi.org/10.3390/s20020479)) menambahkan bahwa sensor EDA/GSR berbasis elektroda jari kurang ergonomis untuk aktivitas mengetik/kelas harian dan sangat sensitif terhadap pergeseran kontak elektroda, sementara gelang riset multi-sensor dengan EDA tervalidasi (seperti Empatica E4) berharga di atas `$1.000 USD`. Oleh karena itu, kombinasi optik `MAX30102 + MPU6050` memberikan kompromi terbaik antara ergonomi harian, akurasi kontekstual, dan biaya rendah (< Rp300.000).

---

## 5. Arsitektur IoT (`ESP32`, MQTT vs HTTP, *Edge-Offline*) & Komparasi *Related Work*

### 5.1 Bukti Keunggulan MQTT over WebSocket & Pemrosesan *Edge-Offline*
- **Simanjuntak & Surantha (2022)** (*Journal of Big Data*, [DOI: 10.1186/s40537-022-00658-4](https://doi.org/10.1186/s40537-022-00658-4)) membuktikan bahwa pada telemetri pemantauan fisiologis IoT real-time, waktu respons **HTTP 4,7 kali lebih lambat dibandingkan MQTT** akibat overhead koneksi TCP berulang.
- **Jara Ochoa et al. (2023)** (*Sensors*, [DOI: 10.3390/s23104896](https://doi.org/10.3390/s23104896)) mengonfirmasi bahwa MQTT dengan header tetap hanya **2 byte** menghasilkan konsumsi daya lebih hemat dan latensi lebih rendah dibanding REST HTTP untuk pengiriman data periodik terus-menerus (seperti telemetri 1 Hz ASHA).
- **Tsao et al. (2022)** (*Emergency Medicine International*, [DOI: 10.1155/2022/7245650](https://doi.org/10.1155/2022/7245650)) memvalidasi arsitektur ESP32 + oksimetri + broker MQTT untuk pemantauan tanda vital real-time, sedangkan **Pintavirooj, Keatsamarn, & Treebupachatsakul (2021)** (*Healthcare*, [DOI: 10.3390/healthcare9030285](https://doi.org/10.3390/healthcare9030285)) memvalidasi penggunaan **WebSocket** untuk streaming grafik tanda vital multi-parameter berlatensi rendah di browser.
- Pada sisi ketahanan perangkat, studi **Segono et al. (2026)** (*Sinkron*, [DOI: 10.33395/sinkron.v10i1.15671](https://doi.org/10.33395/sinkron.v10i1.15671)) dan **Zholdas et al. (2024)** (*IJEECS*, [DOI: 10.11591/ijeecs.v33.i3.pp1486-1499](https://doi.org/10.11591/ijeecs.v33.i3.pp1486-1499)) sama-sama masih bergantung penuh pada server/cloud untuk inferensi atau penyimpanan. ASHA mengatasi celah ini dengan menjalankan seluruh DSP, *motion gating*, evaluasi *threshold*, OLED, dan PWM haptik secara lokal di **edge (ESP32-C3)** sehingga fungsi inti tetap berjalan meskipun Wi-Fi/MQTT terputus (*offline fallback*).

### 5.2 Tabel Komparasi *Related Work* / *State of the Art*

| Sistem / Referensi | Platform / MCU | Sensor | Komunikasi & Arsitektur | Intervensi Aktif | Estimasi Biaya | Keterbatasan Utama Dibanding ASHA |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Empatica E4** (Standar riset, diskontinu) | Embedded proprietary | PPG 64 Hz, EDA 4 Hz, Temp 4 Hz, Accel 32 Hz | BLE + USB (logging lokal) | Tidak ada (pasif) | > $1.690 USD | Sangat mahal, tidak ada aktuator haptik, sudah diskontinu |
| **Empatica EmbracePlus** | Medical watch proprietary | 4-ch PPG, EDA ventral, Temp, Accel 64 Hz + Gyro | BLE -> Empatica Cloud | Pasif (tanpa loop haptik terbuka) | Lisensi institusional | Ekosistem tertutup & biaya langganan cloud tinggi |
| **Apple Watch / Garmin** | Smartwatch komersial | Multi-wavelength PPG, Accel/Gyro, SpO2 | BLE/Wi-Fi -> Cloud vendor | Semi-terbuka (notifikasi/manual) | Rp 4 juta - 12+ juta | OS tertutup, tidak bisa dikustomisasi *closed-loop* haptik atau streaming MQTT mentah |
| **Segono et al. (2026)** (*Sinkron* SINTA) | ESP32-DevKit V1 | MAX30102 + Grove-GSR | Wi-Fi -> Cloud CNN (1,47 dtk) | Tidak ada (pasif) | Rendah (DIY) | Bergantung cloud, tanpa IMU *motion gating*, tanpa intervensi haptik, elektroda GSR kurang praktis |
| **Zholdas et al. (2024)** (*IJEECS* Scopus) | ESP32-PICO | MAX30102 + GSR | Wi-Fi -> Firebase | Tidak ada (pasif) | Rendah (DIY) | Bergantung Firebase (tanpa *offline fallback*), tanpa IMU, pasif |
| **Tsao et al. (2022)** (*Emerg. Med. Int.*) | ESP32 | Pulse oximeter + suhu | MQTT Broker -> Dashboard | Alert pasif | Rendah (DIY) | Fokus pemantauan tanda vital pasif, bukan biofeedback stres *closed-loop* |
| **ASHA (Sistem Usulan)** | **ESP32-C3 Mini OLED 0.42"** | **MAX30102 + MPU6050** | **Edge-first offline + MQTT over WebSocket (1 Hz)** | **Closed-loop haptik 4-6 otomatis & manual + adaptive threshold** | **< Rp 300.000** | Prototipe non-medis; tanpa kanal EDA; sensitif kualitas kontak optik di pergelangan |

---

## 6. Batasan Teknis & Ruang Lingkup Prototipe

1. **Durasi Sesi Mikro (90 Detik) vs Uji Klinis (>= 5 Menit):** Sebagian besar RCT klinis penurunan stres jangka panjang (Balban et al., 2023; Lehrer et al., 2020) memakai durasi latihan 5 hingga 20 menit per sesi. Sesi bawaan ASHA selama 90 detik (9 siklus 4-6) diposisikan sebagai **intervensi mikro akut yang ramah ruang kelas** untuk memicu aktivasi vagal cepat (Laborde et al., 2022), sementara firmware tetap mendukung pengaturan durasi hingga 300 detik (5 menit).
2. **Sampling 100 Hz terhadap `RMSSD`:** Seperti dicatat Mejia-Mejia et al. (2020), sampling PPG 100 Hz memiliki jarak sampel 10 ms yang dapat menambah galat kuantisasi pada `RMSSD`. Firmware ASHA memitigasi hal ini dengan mode `400 Hz` internal / `4x` averaging (`100 Hz` FIFO efektif), **interpolasi puncak parabolik sub-sampel**, filter artefak lonjakan IBI >25%, serta pembatasan `threshold_rmssd` di rentang `18-50 ms`.
3. **Keterbatasan `MAX30102` Tanpa LED Hijau:** Karena `MAX30102` hanya memakai LED merah dan inframerah, kualitas sinyal di pergelangan lebih sensitif terhadap pergeseran kulit dibanding smartwatch ber-LED hijau (Maeda et al., 2011). Pemasangan casing memerlukan kontak rapat di sisi volar pergelangan atau opsi cincin jari bila noise pergelangan tinggi.
4. **Konsekuensi *Motion Gating*:** Memblokir deteksi stres saat `accel_mag >= 0,25 g` efektif menghilangkan *false alarm* akibat berjalan atau olahraga, tetapi berarti deteksi dan pemicu haptik hanya aktif saat pengguna diam atau setelah kembali tenang.

---

## 7. Daftar Pustaka (Format IEEE)

[1] A. S. Ramadianto, I. Kusumadewi, F. Agiananda, and N. W. Raharjanti, "Symptoms of depression and anxiety in Indonesian medical students: association with coping strategy and resilience," *BMC Psychiatry*, vol. 22, no. 1, p. 92, 2022. DOI: https://doi.org/10.1186/s12888-022-03745-1

[2] S. Nurhidayah and D. J. E. Sari, "Hubungan Tingkat Stress dengan Kualitas Tidur pada Mahasiswa Tingkat Akhir," *Jurnal Kesehatan Tambusai*, vol. 6, no. 4, pp. 15803-15812, Dec. 2025. ISSN: 2774-5848.

[3] U. Fauziah, F. N. Herlisnawaty, K. R. Utara, D. A. Rosidi, and M. D. Prastiyo, "Hubungan Tingkat Stres Akademik dengan Kualitas Tidur Mahasiswa," *Jurnal Kesehatan Tambusai*, vol. 7, no. 2, pp. 6940-6948, Jun. 2026. DOI: https://doi.org/10.31004/jkt.v7i2.56654

[4] G. X. D. Tan et al., "Prevalence of anxiety in college and university students: An umbrella review," *Journal of Affective Disorders Reports*, vol. 14, art. 100658, 2023. DOI: https://doi.org/10.1016/j.jadr.2023.100658

[5] C. Hazell et al., "A systematic review and meta-analysis of studies exploring prevalence of non-specific anxiety in undergraduate university students," *BMC Psychiatry*, vol. 23, 2023. DOI: https://doi.org/10.1186/s12888-023-04645-8

[6] Task Force of the European Society of Cardiology and the North American Society of Pacing and Electrophysiology, "Heart Rate Variability: Standards of Measurement, Physiological Interpretation, and Clinical Use," *Circulation*, vol. 93, no. 5, pp. 1043-1065, 1996. DOI: https://doi.org/10.1161/01.CIR.93.5.1043

[7] F. Shaffer and J. P. Ginsberg, "An Overview of Heart Rate Variability Metrics and Norms," *Frontiers in Public Health*, vol. 5, art. 258, Sep. 2017. DOI: https://doi.org/10.3389/fpubh.2017.00258

[8] H.-G. Kim, E.-J. Cheon, D.-S. Bai, Y. H. Lee, and B.-H. Koo, "Stress and Heart Rate Variability: A Meta-Analysis and Review of the Literature," *Psychiatry Investigation*, vol. 15, no. 3, pp. 235-245, 2018. DOI: https://doi.org/10.30773/pi.2017.08.17

[9] S. Laborde, E. Mosley, and J. F. Thayer, "Heart Rate Variability and Cardiac Vagal Tone in Psychophysiological Research - Recommendations for Experiment Planning, Data Analysis, and Data Reporting," *Frontiers in Psychology*, vol. 8, art. 213, 2017. DOI: https://doi.org/10.3389/fpsyg.2017.00213

[10] M. L. Munoz, A. van Roon, H. Riese, C. Thio, E. Oostenbroek, I. Westrik, E. J. C. de Geus, R. Gansevoort, J. Lefrandt, I. M. Nolte, and H. Snieder, "Validity of (Ultra-)Short Recordings for Heart Rate Variability Measurements," *PLOS ONE*, vol. 10, no. 9, art. e0138921, 2015. DOI: https://doi.org/10.1371/journal.pone.0138921

[11] A. Schafer and J. Vagedes, "How accurate is pulse rate variability as an estimate of heart rate variability? A review on studies comparing photoplethysmographic technology with an electrocardiogram," *International Journal of Cardiology*, vol. 166, no. 1, pp. 15-29, 2013. DOI: https://doi.org/10.1016/j.ijcard.2012.03.119

[12] N. Pinheiro, R. Couceiro, J. Henriques, J. Muehlsteff, I. Quintal, L. Goncalves, and P. Carvalho, "Can PPG be used for HRV analysis?" in *Proc. 38th Annu. Int. Conf. IEEE Eng. Med. Biol. Soc. (EMBC)*, Orlando, FL, USA, 2016, pp. 2945-2949. DOI: https://doi.org/10.1109/EMBC.2016.7591347

[13] K. Georgiou, A. V. Larentzakis, N. N. Khamis, G. I. Alsuhaibani, Y. A. Alaska, and E. J. Giallafos, "Can Wearable Devices Accurately Measure Heart Rate Variability? A Systematic Review," *Folia Medica*, vol. 60, no. 1, pp. 7-20, 2018. DOI: https://doi.org/10.2478/folmed-2018-0012

[14] E. Mejia-Mejia, J. M. May, R. Torres, and P. A. Kyriacou, "Pulse rate variability in cardiovascular health: a review on its applications and relationship with heart rate variability," *Physiological Measurement*, vol. 41, no. 7, art. 07TR01, 2020. DOI: https://doi.org/10.1088/1361-6579/ab998c

[15] Y. Maeda, M. Sekine, and T. Tamura, "Relationship Between Measurement Site and Motion Artifacts in Wearable Reflected Photoplethysmography," *Journal of Medical Systems*, vol. 35, no. 5, pp. 969-976, 2011. DOI: https://doi.org/10.1007/s10916-010-9505-0

[16] Y. Maeda, M. Sekine, and T. Tamura, "The Advantages of Wearable Green Reflected Photoplethysmography," *Journal of Medical Systems*, vol. 35, no. 5, pp. 829-834, 2011. DOI: https://doi.org/10.1007/s10916-010-9506-z

[17] M. Sevil, M. Rashid, M. R. Askari, Z. Maloney, I. Hajizadeh, and A. Cinar, "Detection and Characterization of Physical Activity and Psychological Stress from Wristband Data," *Signals*, vol. 1, no. 2, pp. 188-208, 2020. DOI: https://doi.org/10.3390/signals1020011

[18] K. Hovsepian, M. al'Absi, E. Ertin, T. Kamarck, M. Nakajima, and S. Kumar, "cStress: Towards a Gold Standard for Continuous Stress Assessment in the Mobile Environment," in *Proc. ACM Int. Joint Conf. Pervasive and Ubiquitous Computing (UbiComp)*, 2015, pp. 493-504. DOI: https://doi.org/10.1145/2750858.2807526

[19] Z. Zhang, Z. Pi, and B. Liu, "TROIKA: A General Framework for Heart Rate Monitoring Using Wrist-Type Photoplethysmographic Signals During Intensive Physical Exercise," *IEEE Transactions on Biomedical Engineering*, vol. 62, no. 2, pp. 522-531, 2015. DOI: https://doi.org/10.1109/TBME.2014.2359372

[20] P. M. Lehrer and R. Gevirtz, "Heart rate variability biofeedback: how and why does it work?" *Frontiers in Psychology*, vol. 5, art. 756, 2014. DOI: https://doi.org/10.3389/fpsyg.2014.00756

[21] P. Lehrer, K. Kaur, A. Sharma, K. Shah, R. Huseby, J. Bhavsar, P. Sgobba, and Y. Zhang, "Heart Rate Variability Biofeedback Improves Emotional and Physical Health and Performance: A Systematic Review and Meta Analysis," *Applied Psychophysiology and Biofeedback*, vol. 45, pp. 109-129, 2020. DOI: https://doi.org/10.1007/s10484-020-09466-z

[22] A. Zaccaro, A. Piarulli, M. Laurino, E. Garbella, D. Menicucci, B. Neri, and A. Gemignani, "How Breath-Control Can Change Your Life: A Systematic Review on Psycho-Physiological Correlates of Slow Breathing," *Frontiers in Human Neuroscience*, vol. 12, art. 353, 2018. DOI: https://doi.org/10.3389/fnhum.2018.00353

[23] S. Laborde, M. S. Allen, U. Borges, F. E. M. Dosseville, T. J. Hosang, M. Iskra, E. Mosley, C. Salvotti, L. Spolverato, N. Zammit, and F. Javelle, "Effects of voluntary slow breathing on heart rate and heart rate variability: A systematic review and a meta-analysis," *Neuroscience & Biobehavioral Reviews*, vol. 138, art. 104711, 2022. DOI: https://doi.org/10.1016/j.neubiorev.2022.104711

[24] G. W. Fincham, C. Strauss, J. Montero-Marin, and K. Cavanagh, "Effect of breathwork on stress and mental health: A meta-analysis of randomised-controlled trials," *Scientific Reports*, vol. 13, art. 432, 2023. DOI: https://doi.org/10.1038/s41598-022-27247-y

[25] M. Y. Balban, E. Neri, M. M. Kogon, L. Weed, B. Nouriani, B. Jo, G. Holl, J. M. Zeitzer, D. Spiegel, and A. D. Huberman, "Brief structured respiration practices enhance mood and reduce physiological arousal," *Cell Reports Medicine*, vol. 4, no. 1, art. 100895, 2023. DOI: https://doi.org/10.1016/j.xcrm.2022.100895

[26] I. Van Diest, K. Verstappen, A. E. Aubert, D. Widjaja, D. Vansteenwegen, and E. Vlemincx, "Inhalation/Exhalation ratio modulates the effect of slow breathing on heart rate variability and relaxation," *Applied Psychophysiology and Biofeedback*, vol. 39, pp. 171-180, 2014. DOI: https://doi.org/10.1007/s10484-014-9253-x

[27] D. Bae, J. J. L. Matthews, J. J. Chen, and L. Mah, "Increased exhalation to inhalation ratio during breathing enhances high-frequency heart rate variability in healthy adults," *Psychophysiology*, vol. 58, no. 11, art. e13905, 2021. DOI: https://doi.org/10.1111/psyp.13905

[28] P. Miri, E. Jusuf, A. Uusberg, H. Margarit, R. Flory, K. Isbister, K. Marzullo, and J. J. Gross, "Evaluating a Personalizable, Inconspicuous Vibrotactile (PIV) Breathing Pacer for In-the-Moment Affect Regulation," in *Proc. CHI Conf. Human Factors in Computing Systems (CHI '20)*, 2020. DOI: https://doi.org/10.1145/3313831.3376757

[29] R. T. Azevedo, N. Bennett, A. Bilicki, J. Hooper, F. Markopoulou, and M. Tsakiris, "The calming effect of a new wearable device during the anticipation of public speech," *Scientific Reports*, vol. 7, art. 2285, 2017. DOI: https://doi.org/10.1038/s41598-017-02274-2

[30] P. E. Paredes, Y. Zhou, N. A. Hamdan, S. Balters, E. Murnane, W. Ju, and J. A. Landay, "Just Breathe: In-Car Interventions for Guided Slow Breathing," *Proc. ACM Interact. Mob. Wearable Ubiquitous Technol. (IMWUT)*, vol. 2, no. 1, art. 28, Mar. 2018. DOI: https://doi.org/10.1145/3191760

[31] J. Costa, A. T. Adams, M. F. Jung, F. Guimbretiere, and T. Choudhury, "EmotionCheck: Leveraging Bodily Signals and False Feedback to Regulate our Emotions," in *Proc. ACM UbiComp '16*, 2016, pp. 758-769. DOI: https://doi.org/10.1145/2971648.2971752

[32] K. Y. Choi and H. Ishii, "ambienBeat: Wrist-worn Mobile Tactile Biofeedback for Heart Rate Rhythmic Regulation," in *Proc. ACM TEI '20*, 2020. DOI: https://doi.org/10.1145/3374920.3374938

[33] B. Yu, M. Funk, J. Hu, Q. Wang, and L. Feijs, "Biofeedback for Everyday Stress Management: A Systematic Review," *Frontiers in ICT*, vol. 5, art. 23, 2018. DOI: https://doi.org/10.3389/fict.2018.00023

[34] P. Schmidt, A. Reiss, R. Duerichen, C. Marberger, and K. Van Laerhoven, "Introducing WESAD, a Multimodal Dataset for Wearable Stress and Affect Detection," in *Proc. 20th ACM ICMI*, 2018, pp. 400-408. DOI: https://doi.org/10.1145/3242969.3242985

[35] Y. S. Can, B. Arnrich, and C. Ersoy, "Stress detection in daily life scenarios using smart phones and wearable sensors: A survey," *Journal of Biomedical Informatics*, vol. 92, art. 103139, 2019. DOI: https://doi.org/10.1016/j.jbi.2019.103139

[36] E. Smets, E. Rios Velazquez, G. Schiavone, I. Chakroun, E. D'Hondt, W. De Raedt et al., "Large-scale wearable data reveal digital phenotypes for daily-life stress detection," *npj Digital Medicine*, vol. 1, art. 67, 2018. DOI: https://doi.org/10.1038/s41746-018-0074-9

[37] V. Mishra, G. Pope, S. Lord, S. Lewia, B. Lowens, K. Caine, S. Sen, R. Halter, and D. Kotz, "Continuous Detection of Physiological Stress with Commodity Hardware," *ACM Trans. Comput. Healthcare*, vol. 1, no. 2, Apr. 2020. DOI: https://doi.org/10.1145/3361562

[38] V. Mishra, S. Sen, G. Chen, T. Hao, J. Rogers, C.-H. Chen, and D. Kotz, "Evaluating the Reproducibility of Physiological Stress Detection Models," *Proc. ACM IMWUT*, vol. 4, no. 4, Dec. 2020. DOI: https://doi.org/10.1145/3432220

[39] G. Vos, K. Trinh, Z. Sarnyai, and M. Rahimi Azghadi, "Generalizable machine learning for stress monitoring from wearable devices: A systematic literature review," *International Journal of Medical Informatics*, vol. 173, art. 105026, 2023. DOI: https://doi.org/10.1016/j.ijmedinf.2023.105026

[40] I. Nahum-Shani, S. N. Smith, B. J. Spring, L. M. Collins, K. Witkiewitz, A. Tewari, and S. A. Murphy, "Just-in-Time Adaptive Interventions (JITAIs) in Mobile Health: Key Components and Design Principles for Ongoing Health Behavior Support," *Annals of Behavioral Medicine*, vol. 52, no. 6, pp. 446-462, 2018. DOI: https://doi.org/10.1007/s12160-016-9830-8

[41] S. L. Battalio, D. E. Conroy, W. Dempsey, P. Liao, M. Menictas, S. A. Murphy et al., "Sense2Stop: A micro-randomized trial using wearable sensors to optimize a just-in-time-adaptive stress management intervention for smoking relapse prevention," *Contemporary Clinical Trials*, vol. 109, art. 106534, 2021. DOI: https://doi.org/10.1016/j.cct.2021.106534

[42] A. Tazarv, S. Labbaf, S. M. Reich, N. D. Dutt, A.-M. Rahmani, and M. Levorato, "Personalized Stress Monitoring using Wearable Sensors in Everyday Settings," in *Proc. 43rd Annu. Int. Conf. IEEE EMBC*, 2021. DOI: https://doi.org/10.1109/EMBC46164.2021.9630224

[43] A. Tazarv, S. Labbaf, A. Rahmani, N. Dutt, and M. Levorato, "Active Reinforcement Learning for Personalized Stress Monitoring in Everyday Settings," in *Proc. ACM*, 2023. DOI: https://doi.org/10.1145/3580252.3586979

[44] M. van Dooren, J. J. G. de Vries, and J. H. Janssen, "Emotional sweating across the body: Comparing 16 different skin conductance measurement locations," *Physiology & Behavior*, vol. 106, no. 2, pp. 298-304, 2012. DOI: https://doi.org/10.1016/j.physbeh.2012.01.020

[45] H. F. Posada-Quintero and K. H. Chon, "Innovations in Electrodermal Activity Data Collection and Signal Processing," *Sensors*, vol. 20, no. 2, art. 479, 2020. DOI: https://doi.org/10.3390/s20020479

[46] Y. Segono, E. Y. M. Hutagalung, H. G. Simbolon, N. I. Us, and A. Ridwan, "IoT-Based Stress Monitoring Using CNN for HRV-GSR Analysis," *Sinkron: Jurnal dan Penelitian Teknik Informatika*, vol. 10, no. 1, 2026. DOI: https://doi.org/10.33395/sinkron.v10i1.15671

[47] N. Zholdas, O. Postolache, M. Mansurova, B. Belgibaev, M. Kunelbayev, and T. Sarsembayeva, "Development of a wearable monitor to identify stress levels using internet of things," *Indonesian Journal of Electrical Engineering and Computer Science (IJEECS)*, vol. 33, no. 3, pp. 1486-1499, Mar. 2024. DOI: https://doi.org/10.11591/ijeecs.v33.i3.pp1486-1499

[48] Y.-C. Tsao, F.-J. Cheng, Y.-H. Li, and L.-D. Liao, "An IoT-Based Smart System with an MQTT Broker for Individual Patient Vital Sign Monitoring in Potential Emergency or Prehospital Applications," *Emergency Medicine International*, vol. 2022, art. 7245650, 2022. DOI: https://doi.org/10.1155/2022/7245650

[49] C. Pintavirooj, T. Keatsamarn, and T. Treebupachatsakul, "Multi-Parameter Vital Sign Telemedicine System Using Web Socket for COVID-19 Pandemics," *Healthcare*, vol. 9, no. 3, art. 285, 2021. DOI: https://doi.org/10.3390/healthcare9030285

[50] E. Simanjuntak and N. Surantha, "Multiple time series database on microservice architecture for IoT-based sleep monitoring system," *Journal of Big Data*, vol. 9, art. 108, Dec. 2022. DOI: https://doi.org/10.1186/s40537-022-00658-4

[51] H. J. Jara Ochoa, R. Pena, Y. Ledo Mezquita, E. Gonzalez, and S. Camacho-Leon, "Comparative Analysis of Power Consumption between MQTT and HTTP Protocols in an IoT Platform Designed and Implemented for Remote Real-Time Monitoring of Long-Term Cold Chain Transport Operations," *Sensors*, vol. 23, no. 10, art. 4896, May 2023. DOI: https://doi.org/10.3390/s23104896

[52] M. Wu, H. Cao, H.-L. Nguyen, K. Surmacz, and C. Hargrove, "Modeling perceived stress via HRV and accelerometer sensor streams," in *Proc. 37th Annu. Int. Conf. IEEE Eng. Med. Biol. Soc. (EMBC)*, 2015. DOI: https://doi.org/10.1109/EMBC.2015.7318686
