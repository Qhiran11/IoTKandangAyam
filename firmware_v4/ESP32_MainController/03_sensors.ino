/*
 * ============================================================================
 * MODUL 03 - AKUISISI SENSOR BERGILIRAN NON-BLOCKING (STAGGERED STATE MACHINE)
 * ============================================================================
 * Berjalan di CORE 1 (Zero-Lag):
 *   - DS18B20    : Request tiap 3 dtk, baca setelah 800 ms tanpa delay().
 *   - 4x DHT22   : Dibaca 1 sensor setiap 600 ms (4 sensor = 2.4 dtk) di Core 1
 *                  sehingga tidak pernah memblokir Wi-Fi/WebServer di Core 0!
 *   - Gas MQ     : 8 sampel cepat tiap 1 dtk (~1.2 ms) + EMA + preheat 60 dtk.
 *   - Ultrasonik : 1 ping per 65 ms (tanpa delay(30)!) hingga 7 sampel median,
 *                  lalu istirahat 2 dtk.
 * ============================================================================
 */

static unsigned long sLastDsCycleMs  = 0;
static unsigned long sDsReqMs        = 0;
static bool          sDsConvActive   = false;

static unsigned long sLastDhtStepMs  = 0;
static uint8_t       sNextDhtIdx     = 0;

static unsigned long sLastGasMs      = 0;

static unsigned long sLastUsStepMs   = 0;
static bool          sUsInRest       = false;
static uint8_t       sUsShotIdx      = 0;
static uint8_t       sUsValidCnt     = 0;
static float         sUsVals[7];

static float measureSinglePingCm(float minValidCm) {
  digitalWrite(PIN_US_TRIG, LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_US_TRIG, HIGH);
  delayMicroseconds(15);
  digitalWrite(PIN_US_TRIG, LOW);

  // Timeout 15.000 us = maks ~257 cm (> US_MAX_VALID_CM 200 cm) -> anti-freeze!
  unsigned long durUs = pulseIn(PIN_US_ECHO, HIGH, 15000UL);
  if (durUs == 0) return NAN;

  float distCm = (durUs * 0.0343f) / 2.0f;
  if (distCm < minValidCm || distCm > US_MAX_VALID_CM) return NAN;
  return distCm;
}

static void stepDs18NonBlocking(unsigned long now) {
  if (!sDsConvActive) {
    if (sLastDsCycleMs == 0 || (now - sLastDsCycleMs >= DS18_CYCLE_INTERVAL_MS)) {
      dsWaterproof.requestTemperatures();
      sDsReqMs      = now;
      sDsConvActive = true;
    }
    return;
  }

  if (now - sDsReqMs >= 800UL) {
    sDsConvActive  = false;
    sLastDsCycleMs = now;
    float t = dsWaterproof.getTempCByIndex(0);

    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    if (!isnan(t) && t > -5.0f && t < 65.0f) {
      data.dsTemp      = t;
      data.dsOk        = true;
      data.dsFailCount = 0;
    } else {
      data.dsFailCount++;
      if (data.dsFailCount >= 2) {
        data.dsTemp = NAN;
        data.dsOk   = false;
      }
    }
    xSemaphoreGive(xStateMutex);
  }
}

static void stepOneDhtNonBlocking(unsigned long now) {
  if (now - sLastDhtStepMs < DHT_STEP_INTERVAL_MS) return;
  sLastDhtStepMs = now;

  uint8_t idx = sNextDhtIdx;
  sNextDhtIdx = (uint8_t)((sNextDhtIdx + 1) % 4);

  // Baca hardware DHT di luar Mutex (hanya 1 sensor per giliran di Core 1!)
  float rawT = dhtList[idx]->readTemperature();
  float rawH = dhtList[idx]->readHumidity();

  bool valid = (!isnan(rawT) && !isnan(rawH) &&
                rawT > 5.0f && rawT < 65.0f &&
                rawH >= 5.0f && rawH <= 100.0f);

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (valid) {
    float adjT = rawT + cfg.dhtTempOffset;
    float adjH = constrain(rawH + cfg.dhtHumOffset, 0.0f, 100.0f);

    // FAILSAFE LAYER 1: Slew-rate filter (tolak glitch spike > 8C dalam 1 siklus)
    if (data.dhtZones[idx].ok &&
        fabs(adjT - data.dhtZones[idx].temp) > MAX_TEMP_JUMP_PER_CYCLE_C &&
        data.dhtZones[idx].spikeCount == 0) {
      data.dhtZones[idx].spikeCount = 1;
      DBG_PRINTF("[SENSOR] Glitch spike diabaikan pada DHT #%u (%.1f -> %.1f C)\n",
                 idx + 1, data.dhtZones[idx].temp, adjT);
    } else {
      data.dhtZones[idx].temp       = adjT;
      data.dhtZones[idx].hum        = adjH;
      data.dhtZones[idx].ok         = true;
      data.dhtZones[idx].failCount  = 0;
      data.dhtZones[idx].spikeCount = 0;
    }
  } else {
    data.dhtZones[idx].failCount++;
    if (data.dhtZones[idx].failCount >= 3) {
      data.dhtZones[idx].ok = false;
    }
  }
  xSemaphoreGive(xStateMutex);
}

static void stepGasNonBlocking(unsigned long now) {
  if (now - sLastGasMs < GAS_INTERVAL_MS) return;
  sLastGasMs = now;

  bool enabled = true;
  int  warnAdc = DEFAULT_GAS_WARN_ADC;
  int  dangAdc = DEFAULT_GAS_DANGER_ADC;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  enabled = cfg.gasEnabled;
  warnAdc = cfg.gasWarnAdc;
  dangAdc = cfg.gasDangerAdc;
  xSemaphoreGive(xStateMutex);

  if (!enabled) {
    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    data.gasAdcRaw     = 0;
    data.gasAdcEma     = 0.0f;
    data.gasVoltage    = 0.0f;
    data.gasPreheating = false;
    strncpy(data.gasStatus, "DISABLED", sizeof(data.gasStatus) - 1);
    xSemaphoreGive(xStateMutex);
    return;
  }

  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(PIN_GAS_AO);
    delayMicroseconds(120);
  }
  int raw = (int)(sum / 8);

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  data.gasAdcRaw = raw;
  if (data.gasAdcEma <= 0.1f) data.gasAdcEma = (float)raw;
  else                        data.gasAdcEma = 0.25f * raw + 0.75f * data.gasAdcEma;

  data.gasVoltage    = (data.gasAdcEma / 4095.0f) * 3.3f;
  data.gasPreheating = (now - bootMs < GAS_PREHEAT_MS);

  const char* st = "AMAN";
  if (data.gasPreheating)               st = "PREHEAT";
  else if (data.gasAdcEma >= dangAdc)   st = "BAHAYA";
  else if (data.gasAdcEma >= warnAdc)   st = "WASPADA";
  strncpy(data.gasStatus, st, sizeof(data.gasStatus) - 1);
  data.gasStatus[sizeof(data.gasStatus) - 1] = '\0';
  xSemaphoreGive(xStateMutex);
}

static void stepUltrasonicNonBlocking(unsigned long now) {
  bool  usOn       = true;
  bool  useFloat   = false;
  float minValidCm = DEFAULT_US_MIN_VALID_CM;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  usOn       = cfg.usEnabled;
  useFloat   = cfg.useFloatSwitch;
  minValidCm = cfg.usMinValidCm;
  data.floatSwitchFull = useFloat ? (digitalRead(PIN_FLOAT_FULL) == LOW) : false;
  xSemaphoreGive(xStateMutex);

  if (!usOn) {
    sUsShotIdx  = 0;
    sUsValidCnt = 0;
    sUsInRest   = false;
    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    data.waterDistCm   = NAN;
    data.waterPct      = NAN;
    data.waterSensorOk = false;
    data.usFailCount   = 0;
    xSemaphoreGive(xStateMutex);
    return;
  }

  if (sUsInRest) {
    if (now - sLastUsStepMs >= US_BURST_REST_MS) {
      sUsInRest   = false;
      sUsShotIdx  = 0;
      sUsValidCnt = 0;
    }
    return;
  }

  if (now - sLastUsStepMs < US_PING_STEP_MS) return;
  sLastUsStepMs = now;

  // Tembak HANYA 1 ping per siklus (tanpa delay(30)!)
  float d = measureSinglePingCm(minValidCm);
  if (!isnan(d) && sUsValidCnt < 7) {
    sUsVals[sUsValidCnt++] = d;
  }
  sUsShotIdx++;

  if (sUsShotIdx < 7) return;

  // 7 ping selesai -> hitung median & masuk jeda istirahat 2 detik
  sUsInRest = true;
  if (sUsValidCnt < 3) {
    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    data.usFailCount++;
    if (data.usFailCount >= 2) {
      data.waterSensorOk = false;
    }
    xSemaphoreGive(xStateMutex);
    return;
  }

  for (int i = 1; i < sUsValidCnt; i++) {
    float key = sUsVals[i];
    int j = i - 1;
    while (j >= 0 && sUsVals[j] > key) {
      sUsVals[j + 1] = sUsVals[j];
      j--;
    }
    sUsVals[j + 1] = key;
  }

  float medianCm = sUsVals[sUsValidCnt / 2];

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  data.waterDistCm   = medianCm;
  data.waterSensorOk = true;
  data.usFailCount   = 0;

  float span = cfg.tankEmptyCm - cfg.tankFullCm;
  if (span > 1.0f) {
    float pct = ((cfg.tankEmptyCm - medianCm) / span) * 100.0f;
    data.waterPct = constrain(pct, 0.0f, 100.0f);
  } else {
    data.waterPct = 0.0f;
  }
  xSemaphoreGive(xStateMutex);
}

void stepSensorsNonBlocking() {
  unsigned long now = millis();
  stepDs18NonBlocking(now);
  stepOneDhtNonBlocking(now);
  stepGasNonBlocking(now);
  stepUltrasonicNonBlocking(now);
}

// Dipanggil dengan xStateMutex SUDAH dipegang!
void computeMetricsLocked() {
  int maxZones = cfg.dht4InsideCoop ? 4 : 3;
  float tSum = 0.0f, tMin = 999.0f, tMax = -999.0f;
  float hSum = 0.0f, hMax = -999.0f;
  int tCnt = 0, hCnt = 0;

  for (int i = 0; i < maxZones; i++) {
    if (data.dhtZones[i].ok) {
      float t = data.dhtZones[i].temp;
      float h = data.dhtZones[i].hum;
      tSum += t; tCnt++;
      if (t < tMin) tMin = t;
      if (t > tMax) tMax = t;
      hSum += h; hCnt++;
      if (h > hMax) hMax = h;
    }
  }

  if (cfg.ds18InCoopAvg && data.dsOk) {
    tSum += data.dsTemp; tCnt++;
    if (data.dsTemp < tMin) tMin = data.dsTemp;
    if (data.dsTemp > tMax) tMax = data.dsTemp;
  }

  if (tCnt > 0) {
    data.tempCoopAvg = tSum / tCnt;
    data.tempCoopMax = tMax;
    data.tempDelta   = (tCnt > 1) ? (tMax - tMin) : 0.0f;
  } else if (data.dsOk) {
    // Graceful degradation: semua DHT gagal -> pakai probe DS18B20 sebagai cadangan suhu!
    data.tempCoopAvg = data.dsTemp;
    data.tempCoopMax = data.dsTemp;
    data.tempDelta   = 0.0f;
  } else {
    data.tempCoopAvg = NAN;
    data.tempCoopMax = NAN;
    data.tempDelta   = 0.0f;
  }

  if (hCnt > 0) {
    data.humCoopAvg = hSum / hCnt;
    data.humCoopMax = hMax;
    data.anyHumOk   = true;
  } else {
    data.humCoopAvg = NAN;
    data.humCoopMax = NAN;
    data.anyHumOk   = false;
  }

  const char* thStatus = "SENSOR_ERROR";
  if (!isnan(data.tempCoopAvg) && data.anyHumOk) {
    float T  = data.tempCoopAvg;
    float RH = data.humCoopAvg;
    data.thi = (1.8f * T + 32.0f) - (0.55f - 0.0055f * RH) * (1.8f * T - 26.0f);

    if (data.thi >= 76.0f || T >= cfg.mistTempOn)            thStatus = "HEAT_STRESS";
    else if (data.thi >= cfg.fanThiOn || T >= cfg.fanTempOn) thStatus = "WASPADA";
    else if (T < 18.0f)                                      thStatus = "DINGIN";
    else                                                     thStatus = "NYAMAN";
  } else if (!isnan(data.tempCoopAvg)) {
    data.thi = NAN;
    thStatus = (data.tempCoopAvg >= cfg.mistTempOn) ? "HEAT_STRESS" :
               (data.tempCoopAvg >= cfg.fanTempOn)  ? "WASPADA" : "NYAMAN";
  } else {
    data.thi = NAN;
    thStatus = "SENSOR_ERROR";
  }

  strncpy(data.thermalStatus, thStatus, sizeof(data.thermalStatus) - 1);
  data.thermalStatus[sizeof(data.thermalStatus) - 1] = '\0';
}
