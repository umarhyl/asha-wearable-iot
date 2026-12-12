#include "sensors.h"
#include <Wire.h>
#include <math.h>
#include "config.h"
#include <MAX30105.h>

static MAX30105 particleSensor;

void SensorManager::begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  initMax30102();
  initMpu6050();
}

void SensorManager::initMax30102() {
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST, I2C_ADDR_MAX30102)) {
    Serial.println("[SENS] MAX30102 tidak terdeteksi di 0x57!");
    reading_.maxOk = false;
    return;
  }
  // 400 Hz internal / 4x FIFO avg = 100 Hz output efektif (10 ms/sampel).
  // Pulse 411 us (18-bit) + rentang ADC 16384 nA: SNR lebih baik untuk PPG pergelangan yang lemah,
  // dan tidak cepat jenuh saat arus LED dinaikkan AGC.
  irAmp_ = PPG_IR_AMP_START;
  particleSensor.setup(irAmp_, 4, 2, 400, 411, 16384);
  // Red LED cukup redup (indikator hidup); ekstraksi BPM/HRV hanya memakai kanal IR
  particleSensor.setPulseAmplitudeRed(0x04);
  particleSensor.setPulseAmplitudeIR(irAmp_);
  lastAgcMs_ = 0;
  reading_.maxOk = true;
  Serial.println("[SENS] MAX30102 siap (0x57)");
}

void SensorManager::initMpu6050() {
  Wire.beginTransmission(I2C_ADDR_MPU6050);
  Wire.write(0x6B);  // PWR_MGMT_1
  Wire.write(0x00);  // Wake up MPU6050
  if (Wire.endTransmission() != 0) {
    Serial.println("[SENS] MPU6050 tidak terdeteksi di 0x68!");
    reading_.mpuOk = false;
    return;
  }

  Wire.beginTransmission(I2C_ADDR_MPU6050);
  Wire.write(0x1C);  // ACCEL_CONFIG: +/- 2g (16384 LSB/g)
  Wire.write(0x00);
  Wire.endTransmission();

  reading_.mpuOk = true;
  Serial.println("[SENS] MPU6050 siap (0x68)");
}

void SensorManager::updateMpu6050() {
  if (!reading_.mpuOk) return;
  Wire.beginTransmission(I2C_ADDR_MPU6050);
  Wire.write(0x3B);  // ACCEL_XOUT_H
  if (Wire.endTransmission(false) != 0) return;

  if (Wire.requestFrom(I2C_ADDR_MPU6050, static_cast<uint8_t>(6)) != 6) return;
  int16_t rawX = (Wire.read() << 8) | Wire.read();
  int16_t rawY = (Wire.read() << 8) | Wire.read();
  int16_t rawZ = (Wire.read() << 8) | Wire.read();

  float ax = static_cast<float>(rawX) / 16384.0f;
  float ay = static_cast<float>(rawY) / 16384.0f;
  float az = static_cast<float>(rawZ) / 16384.0f;

  // Hilangkan komponen gravitasi 1.0g agar akselerasi dinamis tangan terukur bersih
  float mag = sqrtf(ax * ax + ay * ay + az * az);
  float dyn = fabsf(mag - 1.0f);
  reading_.accelMag = 0.80f * reading_.accelMag + 0.20f * dyn;
}

float SensorManager::recentMeanIbi() const {
  // Rata-rata maksimal 5 IBI terakhir sebagai acuan penolakan artefak (lebih stabil dari 1 IBI)
  if (ibiCount_ == 0) return 0.0f;
  const uint8_t n = ibiCount_ < 5 ? ibiCount_ : 5;
  float sum = 0.0f;
  for (uint8_t i = 1; i <= n; i++) {
    sum += ibiBuf_[(ibiHead_ + IBI_BUF_SIZE - i) % IBI_BUF_SIZE];
  }
  return sum / static_cast<float>(n);
}

void SensorManager::recordIbi(float ibiMs) {
  if (ibiCount_ >= 3) {
    const float ref = recentMeanIbi();
    if (fabsf(ibiMs - ref) > ref * IBI_ARTIFACT_DIFF_RATIO) {
      ibiRejectStreak_++;
      dbgIbiRej_++;
      if (ibiRejectStreak_ < 3) {
        return;  // Tolak artefak/ektopik tunggal (>25% dari rata-rata IBI terakhir)
      }
      // 3 detak berturut-turut bergeser: anggap ritme memang berubah, mulai jendela baru.
      // BPM/RMSSD lama tidak dipakai lagi sampai terkumpul 4 IBI baru.
      ibiCount_ = 0;
      ibiHead_ = 0;
      hrvReady_ = false;
      updateValidity();
    }
  }
  ibiRejectStreak_ = 0;
  dbgIbiOk_++;
  ibiBuf_[ibiHead_] = ibiMs;
  ibiHead_ = (ibiHead_ + 1) % IBI_BUF_SIZE;
  if (ibiCount_ < IBI_BUF_SIZE) ibiCount_++;
  recomputeHrv();
}

void SensorManager::recomputeHrv() {
  if (ibiCount_ < 4) return;
  float sumIbi = 0.0f;
  for (uint8_t i = 0; i < ibiCount_; i++) {
    sumIbi += ibiBuf_[i];
  }
  float meanIbi = sumIbi / static_cast<float>(ibiCount_);
  float bpm = 60000.0f / meanIbi;

  // Hitung RMSSD berurutan dari buffer melingkar (tertua -> terbaru)
  uint8_t start = (ibiCount_ == IBI_BUF_SIZE) ? ibiHead_ : 0;
  float sumSqDiff = 0.0f;
  for (uint8_t i = 1; i < ibiCount_; i++) {
    uint8_t idxPrev = (start + i - 1) % IBI_BUF_SIZE;
    uint8_t idxCurr = (start + i) % IBI_BUF_SIZE;
    float d = ibiBuf_[idxCurr] - ibiBuf_[idxPrev];
    sumSqDiff += d * d;
  }
  float rmssd = sqrtf(sumSqDiff / static_cast<float>(ibiCount_ - 1));

  reading_.bpm = constrain(bpm, 40.0f, 190.0f);
  reading_.rmssd = constrain(rmssd, 5.0f, 150.0f);
  hrvReady_ = true;
  updateValidity();
}

void SensorManager::computeSignalQuality() {
  // Autokorelasi ternormalisasi pada lag 340..1500 ms. Denyut nyata -> puncak tinggi (>0,6) di lag
  // = 1 periode detak; noise/gerak/kontak buruk -> rendah. ~25 ribu operasi, sekali per detik.
  if (sqiCount_ < SQI_LEN) {
    reading_.signalQuality = 0.0f;
    acBpm_ = 0.0f;
    return;
  }
  // Urutkan buffer melingkar, lalu buang goyangan napas/geser lambat dengan mengurangi rata-rata
  // bergerak 1,5 s (berpusat). Denyut >= 40 BPM (periode <= 1,5 s) tetap utuh.
  static float y[SQI_LEN];
  static float cum[SQI_LEN + 1];
  cum[0] = 0.0f;
  for (uint16_t i = 0; i < SQI_LEN; i++) {
    y[i] = sqiBuf_[(sqiHead_ + i) % SQI_LEN];
    cum[i + 1] = cum[i] + y[i];
  }
  constexpr int16_t HALF = 37;  // 75 sampel @ 50 Hz
  static float d[SQI_LEN];
  for (int16_t i = 0; i < static_cast<int16_t>(SQI_LEN); i++) {
    const int16_t a = (i - HALF < 0) ? 0 : i - HALF;
    const int16_t b = (i + HALF + 1 > static_cast<int16_t>(SQI_LEN)) ? SQI_LEN : i + HALF + 1;
    d[i] = y[i] - (cum[b] - cum[a]) / static_cast<float>(b - a);
  }

  float r0 = 0.0f;
  for (uint16_t i = 0; i < SQI_LEN; i++) r0 += d[i] * d[i];
  if (r0 <= 1e-6f) {
    reading_.signalQuality = 0.0f;
    acBpm_ = 0.0f;
    return;
  }

  constexpr uint16_t LAG_MIN = 17;  // 340 ms @ 50 Hz (~176 BPM)
  constexpr uint16_t LAG_MAX = 75;  // 1500 ms (40 BPM)
  float r[LAG_MAX + 2];
  float best = 0.0f;
  for (uint16_t lag = LAG_MIN - 1; lag <= LAG_MAX + 1; lag++) {
    float s = 0.0f;
    for (uint16_t i = 0; i + lag < SQI_LEN; i++) s += d[i] * d[i + lag];
    r[lag] = s / r0 * static_cast<float>(SQI_LEN) / static_cast<float>(SQI_LEN - lag);
    if (lag >= LAG_MIN && lag <= LAG_MAX && r[lag] > best) best = r[lag];
  }
  // Ambil puncak lokal PERTAMA yang >= 90% puncak tertinggi, supaya kelipatan periode
  // (lag 2x, BPM separuh) tidak terpilih.
  uint16_t pick = 0;
  for (uint16_t lag = LAG_MIN; lag <= LAG_MAX; lag++) {
    if (r[lag] >= r[lag - 1] && r[lag] >= r[lag + 1] && r[lag] >= 0.9f * best) {
      pick = lag;
      break;
    }
  }
  if (pick == 0 || best <= 0.0f) {
    reading_.signalQuality = 0.0f;
    acBpm_ = 0.0f;
    return;
  }
  const float denom = r[pick - 1] - 2.0f * r[pick] + r[pick + 1];
  const float frac = (fabsf(denom) > 1e-6f)
                         ? constrain(0.5f * (r[pick - 1] - r[pick + 1]) / denom, -0.5f, 0.5f)
                         : 0.0f;
  acBpm_ = 60000.0f / ((static_cast<float>(pick) + frac) * 20.0f);
  reading_.signalQuality = constrain(r[pick], 0.0f, 1.0f);
}

void SensorManager::updateValidity() {
  const bool qualityOk = reading_.signalQuality >= PPG_SQI_MIN && acBpm_ > 0.0f;
  const bool agree = qualityOk &&
                     fabsf(reading_.bpm - acBpm_) <= acBpm_ * PPG_BPM_AGREE_RATIO;
  reading_.ppgValid = hrvReady_ && qualityOk && agree;
}

void SensorManager::resetPpgState(float dcSeed) {
  dcFilter_ = dcSeed;
  lp1_ = 0.0f;
  lp2_ = 0.0f;
  prevAc_ = 0.0f;
  prevPrevAc_ = 0.0f;
  trough_ = 0.0f;
  riseRef_ = 0.0f;
  candVal_ = 0.0f;
  candRise_ = 0.0f;
  candMs_ = -1.0;
  slopeMax_ = 0.0f;
  slopeMs_ = -1.0;
  lastBeatSampleMs_ = 0.0;
}

size_t SensorManager::formatPpgDebug(char* out, size_t cap) {
  int n = snprintf(out, cap,
                   "{\"amp\":%u,\"beats\":%u,\"ok\":%u,\"rej\":%u,\"drop\":%u,\"gap\":%lu,"
                   "\"valid\":%d,\"bpm\":%.1f,\"rmssd\":%.1f,\"sqi\":%.2f,\"acbpm\":%.1f,\"ir\":[",
                   irAmp_, dbgBeats_, dbgIbiOk_, dbgIbiRej_, dbgDropped_,
                   static_cast<unsigned long>(dbgMaxGapMs_), reading_.ppgValid ? 1 : 0,
                   reading_.bpm, reading_.rmssd, reading_.signalQuality, acBpm_);
  for (uint8_t i = 0; i < dbgCount_ && n > 0 && static_cast<size_t>(n) < cap; i++) {
    n += snprintf(out + n, cap - n, i ? ",%lu" : "%lu", static_cast<unsigned long>(dbgBuf_[i]));
  }
  if (n > 0 && static_cast<size_t>(n) < cap) n += snprintf(out + n, cap - n, "]}");
  dbgCount_ = 0;
  dbgBeats_ = dbgIbiOk_ = dbgIbiRej_ = dbgDropped_ = 0;
  dbgMaxGapMs_ = 0;
  return (n > 0 && static_cast<size_t>(n) < cap) ? static_cast<size_t>(n) : 0;
}

void SensorManager::processIrSample(uint32_t ir, uint32_t nowMs) {
  sampleIndex_++;
  if (PPG_DEBUG_STREAM) {
    if (dbgCount_ < PPG_DEBUG_LEN) dbgBuf_[dbgCount_++] = ir;
    else dbgDropped_++;
  }

  if (ir < PPG_FINGER_IR_THRESHOLD) {
    hrvReady_ = false;
    reading_.ppgValid = false;
    reading_.signalQuality = 0.0f;
    sqiCount_ = 0;
    sqiHead_ = 0;
    reading_.fingerDetected = false;
    // DC 0 = filter diisi ulang dari sampel pertama saat sensor menempel lagi. Kalau diisi nilai
    // "tidak menempel", lompatan ke level kulit terbaca sebagai satu detak raksasa yang macet.
    resetPpgState(0.0f);
    ibiCount_ = 0;
    ibiHead_ = 0;
    ibiRejectStreak_ = 0;
    return;
  }
  reading_.fingerDetected = true;
  if (dcFilter_ < 1.0f) resetPpgState(static_cast<float>(ir));

  // High-pass ~0,3 Hz: buang level DC, napas, dan geseran pelan
  dcFilter_ += 0.02f * (static_cast<float>(ir) - dcFilter_);
  // Inversi sinyal IR karena volume darah puncak menyerap lebih banyak cahaya IR
  const float ac = dcFilter_ - static_cast<float>(ir);
  // 2x low-pass ~4 Hz (gabungan ~3 Hz): buang noise cepat, bentuk gelombang nadi tetap
  lp1_ += 0.25f * (ac - lp1_);
  lp2_ += 0.25f * (lp1_ - lp2_);
  const float x = lp2_;

  // Simpan sinyal terfilter (50 Hz) untuk indeks kualitas; hitung ulang tiap 1 s
  if (++sqiDecim_ >= 2) {
    sqiDecim_ = 0;
    sqiBuf_[sqiHead_] = x;
    sqiHead_ = (sqiHead_ + 1) % SQI_LEN;
    if (sqiCount_ < SQI_LEN) sqiCount_++;
    if (++sqiTick_ >= 50) {
      sqiTick_ = 0;
      computeSignalQuality();
      updateValidity();
    }
  }

  // Detak dinilai dari tinggi kenaikan lembah -> puncak, bukan dari garis nol, sehingga
  // naik-turun baseline karena napas (besar di pergelangan) tidak membuat detak terlewat.
  // Puncak baru dihitung setelah sinyal turun lagi >= 40% dari kenaikannya; riak kecil di
  // lereng naik dan takik dikrotik (puncak kecil kedua) tidak lolos syarat ini.
  riseRef_ *= 0.997f;  // acuan turun pelan (~2,3 s setengah-umur) agar ikut sinyal yang melemah

  // Titik waktu detak = tanjakan tercuram (maksimum turunan pertama) sebelum puncak.
  // Lebih stabil untuk IBI/HRV daripada puncak gelombang yang tumpul (Peralta et al., 2019).
  // Turunan terpusat (x[n] - x[n-2]) lebih tahan noise; titiknya ada di sampel n-1
  const float slope = x - prevPrevAc_;
  if (slope > slopeMax_) {
    slopeMax_ = slope;
    slopeMs_ = (static_cast<double>(sampleIndex_) - 1.0) * static_cast<double>(PPG_FIFO_PERIOD_MS);
  }

  const bool localPeak = prevAc_ > prevPrevAc_ && prevAc_ >= x;
  if (localPeak) {
    const float rise = prevAc_ - trough_;
    // Puncak lebih tinggi menggantikan kandidat lama (bagian dari detak yang sama)
    if (rise > 0.0f && slopeMs_ >= 0.0 && (candMs_ < 0.0 || prevAc_ > candVal_)) {
      candMs_ = slopeMs_;
      candVal_ = prevAc_;
      candRise_ = rise;
    }
  }
  if (candMs_ < 0.0 && x < trough_) {
    trough_ = x;
    slopeMax_ = 0.0f;  // lembah baru: cari tanjakan baru
    slopeMs_ = -1.0;
  }

  // Kandidat yang tidak terkonfirmasi dalam 1,5 s (mis. lonjakan karena gerak/geser sensor)
  // dibuang, dan acuan lembah dimulai ulang supaya deteksi tidak macet.
  const double nowSampleMs = static_cast<double>(sampleIndex_) * static_cast<double>(PPG_FIFO_PERIOD_MS);
  if (candMs_ >= 0.0 && nowSampleMs - candMs_ > 1500.0) {
    candMs_ = -1.0;
    trough_ = x;
    slopeMax_ = 0.0f;
    slopeMs_ = -1.0;
  }

  if (candMs_ >= 0.0 && candVal_ - x >= 0.4f * candRise_) {
    const double peakSampleMs = candMs_;
    const float rise = candRise_;
    candMs_ = -1.0;

    // Jeda minimal adaptif: 60% dari IBI rata-rata, minimal 300 ms
    const float meanIbi = recentMeanIbi();
    const double refractory = max(static_cast<double>(PPG_MIN_REFRACTORY_MS),
                                  meanIbi > 0.0f ? 0.6 * static_cast<double>(meanIbi) : 0.0);
    const double ibi = (lastBeatSampleMs_ > 0.0) ? peakSampleMs - lastBeatSampleMs_ : -1.0;
    const bool bigEnough = rise >= 0.45f * riseRef_;

    if (bigEnough && (ibi < 0.0 || ibi >= refractory)) {
      dbgBeats_++;
      if (ibi >= 330.0 && ibi <= 1500.0) {
        recordIbi(static_cast<float>(ibi));
      }
      // ibi < 0 (detak pertama) atau > 1500 (ada detak terlewat): jadikan titik acuan baru saja
      lastBeatSampleMs_ = peakSampleMs;
      lastBeatMs_ = nowMs;
      reading_.lastBeatMs = nowMs;
      riseRef_ = (riseRef_ <= 0.0f) ? rise : max(rise, 0.7f * riseRef_ + 0.3f * rise);
    }
    trough_ = x;  // mulai cari lembah baru
    slopeMax_ = 0.0f;
    slopeMs_ = -1.0;
  }

  prevPrevAc_ = prevAc_;
  prevAc_ = x;
}

void SensorManager::adjustIrLed(uint32_t nowMs) {
  // AGC arus LED IR: jaga level DC di tengah rentang ADC (tidak terlalu redup, tidak jenuh)
  if (nowMs - lastAgcMs_ < PPG_AGC_INTERVAL_MS) return;
  lastAgcMs_ = nowMs;
  if (dcFilter_ < 1.0f) return;

  uint8_t next = irAmp_;
  if (dcFilter_ > PPG_DC_TARGET_HIGH && irAmp_ > PPG_IR_AMP_MIN) {
    next = (irAmp_ - PPG_IR_AMP_MIN > PPG_IR_AMP_STEP) ? irAmp_ - PPG_IR_AMP_STEP : PPG_IR_AMP_MIN;
  } else if (dcFilter_ < PPG_DC_TARGET_LOW && irAmp_ < PPG_IR_AMP_MAX) {
    next = (PPG_IR_AMP_MAX - irAmp_ > PPG_IR_AMP_STEP) ? irAmp_ + PPG_IR_AMP_STEP : PPG_IR_AMP_MAX;
  }
  if (next == irAmp_) return;

  Serial.printf("[SENS] AGC LED IR 0x%02X -> 0x%02X (DC %.0f)\n", irAmp_, next, dcFilter_);
  const float scale = static_cast<float>(next) / static_cast<float>(irAmp_);
  irAmp_ = next;
  particleSensor.setPulseAmplitudeIR(irAmp_);
  // Level DC melompat saat arus berubah: mulai ulang filter, tapi simpan riwayat IBI
  resetPpgState(dcFilter_ * scale);
}

void SensorManager::updateMax30102(uint32_t nowMs) {
  if (!reading_.maxOk) return;
  particleSensor.check();

  while (particleSensor.available()) {
    const uint32_t ir = particleSensor.getFIFOIR();
    particleSensor.nextSample();
    processIrSample(ir, nowMs);
  }

  adjustIrLed(nowMs);

  if (lastBeatMs_ > 0 && (nowMs - lastBeatMs_ > PPG_NO_BEAT_TIMEOUT_MS)) {
    hrvReady_ = false;
    reading_.ppgValid = false;
  }
}

void SensorManager::update(uint32_t nowMs, SystemState currentState) {
  (void)currentState;
  if (lastUpdateMs_ != 0 && nowMs - lastUpdateMs_ > dbgMaxGapMs_) dbgMaxGapMs_ = nowMs - lastUpdateMs_;
  lastUpdateMs_ = nowMs;
  updateMax30102(nowMs);
  if (nowMs - lastMpuMs_ >= MPU_SAMPLE_INTERVAL_MS) {
    lastMpuMs_ = nowMs;
    updateMpu6050();
  }
}
