/*
 * ============================================================================
 * MODUL 03 - AKUISISI SENSOR BERGILIRAN NON-BLOCKING (v5.0 — TANPA GAS MQ)
 * ============================================================================
 * Sensor Aktif v5.0 (Berjalan di CORE 1, 0 ms blocking delay!):
 *   1-4. 4x DHT22 (D33, D18, D19, D21) : 1 sensor per 600 ms (siklus 2.4 dtk)
 *   5.   1x DS18B20 Waterproof (D4)    : Non-blocking 800 ms tiap 3 dtk
 *   6.   1x Ultrasonik (D25/D26)       : 1 ping per 65 ms (7 sampel median)
 *        + Float Switch Pelampung (D27)
 * ============================================================================
 */

static unsigned long sLastDsCycleMs  = 0;
static unsigned long sDsReqMs        = 0;
static bool          sDsConvActive   = false;

static unsigned long sLastDhtStepMs  = 0;
static uint8_t       sNextDhtIdx     = 0;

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

  float rawT = dhtList[idx]->readTemperature();
  float rawH = dhtList[idx]->readHumidity();

  bool valid = (!isnan(rawT) && !isnan(rawH) &&
                rawT > 5.0f && rawT < 65.0f &&
                rawH >= 5.0f && rawH <= 100.0f);

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (valid) {
    float adjT = rawT + cfg.dhtTempOffset;
    float adjH = constrain(rawH + cfg.dhtHumOffset, 0.0f, 100.0f);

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

  float d = measureSinglePingCm(minValidCm);
  if (!isnan(d) && sUsValidCnt < 7) {
    sUsVals[sUsValidCnt++] = d;
  }
  sUsShotIdx++;

  if (sUsShotIdx < 7) return;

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
