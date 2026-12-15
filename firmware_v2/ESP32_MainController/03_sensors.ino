/*
 * ============================================================================
 * MODUL 03 — AKUISISI SENSOR & PERHITUNGAN METRIK IKLIM (THI / AVERAGE)
 * ============================================================================
 * Mencakup:
 *   - 4x DS18B20 Waterproof (non-blocking)
 *   - 1x DHT22 / Modul PCB V182
 *   - 1x Sensor Gas MQ-135 / MQ-137 (16x oversampling + EMA + preheat)
 *   - 1x Sensor Ultrasonik JSN-SR04T / HC-SR04 (Median Filter 7 sampel) + Float Switch
 *   - Kalkulasi suhu rata-rata, delta gradien, dan THI unggas
 * ============================================================================
 */

// ============================================================================
// 1. SENSOR SUHU WATERPROOF 4x DS18B20 (NON-BLOCKING)
// ============================================================================
void startDs18Conversion() {
  ds1.requestTemperatures();
  ds2.requestTemperatures();
  ds3.requestTemperatures();
  ds4.requestTemperatures();
  dsRequestMs = millis();
  dsConversionActive = true;
}

static bool isValidDsTemp(float t) {
  // Menolak -127.0 (putus) dan 85.0 (power-on reset glitch)
  return (!isnan(t) && t > -5.0f && t < 65.0f);
}

void readDs18Results() {
  float r1 = ds1.getTempCByIndex(0);
  float r2 = ds2.getTempCByIndex(0);
  float r3 = ds3.getTempCByIndex(0);
  float r4 = ds4.getTempCByIndex(0);

  data.t1Ok = isValidDsTemp(r1); data.t1 = data.t1Ok ? r1 : NAN;
  data.t2Ok = isValidDsTemp(r2); data.t2 = data.t2Ok ? r2 : NAN;
  data.t3Ok = isValidDsTemp(r3); data.t3 = data.t3Ok ? r3 : NAN;
  data.t4Ok = isValidDsTemp(r4); data.t4 = data.t4Ok ? r4 : NAN;
}

// ============================================================================
// 2. SENSOR SUHU & KELEMBAPAN UDARA (DHT22 / MODUL V182)
// ============================================================================
void readDhtSensor() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t) && !isnan(h) && t > -5.0f && t < 65.0f && h >= 5.0f && h <= 100.0f) {
    data.dhtTemp = t;
    data.dhtHum  = h;
    data.dhtOk   = true;
    data.dhtFailCount = 0;
  } else {
    data.dhtFailCount++;
    if (data.dhtFailCount >= 3) {
      data.dhtOk = false;
    }
  }
}

// ============================================================================
// 3. SENSOR GAS AMONIA / KUALITAS UDARA (MQ-135 / MQ-137)
// ============================================================================
void readGasSensor() {
  // 16x oversampling untuk meredam noise ADC ESP32
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(PIN_GAS_AO);
    delayMicroseconds(200);
  }
  data.gasAdcRaw = (int)(sum / 16);

  if (data.gasAdcEma <= 0.1f) {
    data.gasAdcEma = (float)data.gasAdcRaw;
  } else {
    // Exponential Moving Average (alpha = 0.25)
    data.gasAdcEma = 0.25f * data.gasAdcRaw + 0.75f * data.gasAdcEma;
  }

  data.gasVoltage = (data.gasAdcEma / 4095.0f) * 3.3f;
  data.gasPreheating = (millis() - bootMs < GAS_PREHEAT_MS);

  if (data.gasPreheating) {
    data.gasStatus = "PREHEAT";
  } else if (data.gasAdcEma >= cfg.gasDangerAdc) {
    data.gasStatus = "BAHAYA";
  } else if (data.gasAdcEma >= cfg.gasWarnAdc) {
    data.gasStatus = "WASPADA";
  } else {
    data.gasStatus = "AMAN";
  }
}

// ============================================================================
// 4. SENSOR JARAK ULTRASONIK TANGKI AIR MINUM (JSN-SR04T / HC-SR04) + FLOAT
// ============================================================================
float measureSinglePingCm() {
  digitalWrite(PIN_US_TRIG, LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_US_TRIG, HIGH);
  delayMicroseconds(20); // 20 us kompatibel untuk JSN-SR04T maupun HC-SR04
  digitalWrite(PIN_US_TRIG, LOW);

  unsigned long durUs = pulseIn(PIN_US_ECHO, HIGH, 25000UL); // timeout ~4.2 meter
  if (durUs == 0) return NAN;

  float distCm = (durUs * 0.0343f) / 2.0f;
  if (distCm < US_MIN_VALID_CM || distCm > US_MAX_VALID_CM) return NAN;
  return distCm;
}

void readUltrasonicSensor() {
#if USE_FLOAT_SWITCH
  data.floatSwitchFull = (digitalRead(PIN_FLOAT_FULL) == LOW);
#else
  data.floatSwitchFull = false;
#endif

  // Median filter dari 7 sampel untuk menolak pantulan embun/tetesan air
  const int SAMPLES = 7;
  float vals[SAMPLES];
  int validCount = 0;

  for (int i = 0; i < SAMPLES; i++) {
    float d = measureSinglePingCm();
    if (!isnan(d)) {
      vals[validCount++] = d;
    }
    delay(35); // Jeda antar ping agar gema dalam tangki mereda
  }

  if (validCount < 3) {
    data.waterSensorOk = false;
    return;
  }

  // Insertion sort untuk mengambil median
  for (int i = 1; i < validCount; i++) {
    float key = vals[i];
    int j = i - 1;
    while (j >= 0 && vals[j] > key) {
      vals[j + 1] = vals[j];
      j--;
    }
    vals[j + 1] = key;
  }

  float medianCm = vals[validCount / 2];
  data.waterDistCm = medianCm;
  data.waterSensorOk = true;

  // Konversi jarak ke persentase tangki (0% - 100%)
  float span = cfg.tankEmptyCm - cfg.tankFullCm;
  if (span > 1.0f) {
    float pct = ((cfg.tankEmptyCm - medianCm) / span) * 100.0f;
    data.waterPct = constrain(pct, 0.0f, 100.0f);
  } else {
    data.waterPct = 0.0f;
  }
}

// ============================================================================
// 5. KALKULASI METRIK IKLIM KANDANG (RATA-RATA, GRADIEN & THI)
// ============================================================================
void computeMetrics() {
  // 1. Hitung rata-rata & hot-spot suhu kandang dari Zona 1-3 (fault-tolerant)
  float temps[3];
  int cnt = 0;
  if (data.t1Ok) temps[cnt++] = data.t1;
  if (data.t2Ok) temps[cnt++] = data.t2;
  if (data.t3Ok) temps[cnt++] = data.t3;

  if (cnt > 0) {
    float sum = 0.0f, tMin = temps[0], tMax = temps[0];
    for (int i = 0; i < cnt; i++) {
      sum += temps[i];
      if (temps[i] < tMin) tMin = temps[i];
      if (temps[i] > tMax) tMax = temps[i];
    }
    data.tempCoopAvg = sum / cnt;
    data.tempCoopMax = tMax;
    data.tempDelta   = tMax - tMin;
  } else if (data.dhtOk) {
    // Fallback otomatis ke DHT jika ketiga DS18B20 gagal
    data.tempCoopAvg = data.dhtTemp;
    data.tempCoopMax = data.dhtTemp;
    data.tempDelta   = 0.0f;
  } else {
    data.tempCoopAvg = NAN;
    data.tempCoopMax = NAN;
    data.tempDelta   = 0.0f;
  }

  // 2. Hitung THI (Temperature-Humidity Index) untuk ayam petelur
  if (!isnan(data.tempCoopAvg) && data.dhtOk) {
    float T = data.tempCoopAvg;
    float RH = data.dhtHum;
    data.thi = (1.8f * T + 32.0f) - (0.55f - 0.0055f * RH) * (1.8f * T - 26.0f);

    if (data.thi >= 76.0f || T >= 30.5f) {
      data.thermalStatus = "HEAT_STRESS";
    } else if (data.thi >= 72.0f || T >= 28.0f) {
      data.thermalStatus = "WASPADA";
    } else if (T < 18.0f) {
      data.thermalStatus = "DINGIN";
    } else {
      data.thermalStatus = "NYAMAN";
    }
  } else if (!isnan(data.tempCoopAvg)) {
    data.thi = NAN;
    data.thermalStatus = (data.tempCoopAvg >= 30.0f) ? "HEAT_STRESS" :
                         (data.tempCoopAvg >= 28.0f) ? "WASPADA" : "NYAMAN";
  } else {
    data.thi = NAN;
    data.thermalStatus = "SENSOR_ERROR";
  }
}
