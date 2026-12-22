/*
 * ============================================================================
 * MODUL 03 — AKUISISI SENSOR (4x DHT11 + 1x DS18B20 + GAS MQ + ULTRASONIK + THI)
 * ============================================================================
 */

void startDs18Conversion() {
  dsWaterproof.requestTemperatures();
  dsRequestMs = millis();
  dsConversionActive = true;
}

void readDs18Result() {
  float t = dsWaterproof.getTempCByIndex(0);
  // Menolak -127.0 (putus) dan 85.0 (power-on reset glitch)
  if (!isnan(t) && t > -5.0f && t < 65.0f) {
    data.dsTemp = t;
    data.dsOk   = true;
  } else {
    data.dsTemp = NAN;
    data.dsOk   = false;
  }
}

void readAllDhtSensors() {
  for (int i = 0; i < 4; i++) {
    float t = dhtList[i]->readTemperature();
    float h = dhtList[i]->readHumidity();
    if (!isnan(t) && !isnan(h) && t > -5.0f && t < 65.0f && h >= 5.0f && h <= 100.0f) {
      data.dhtZones[i].temp      = t;
      data.dhtZones[i].hum       = h;
      data.dhtZones[i].ok        = true;
      data.dhtZones[i].failCount = 0;
    } else {
      data.dhtZones[i].failCount++;
      if (data.dhtZones[i].failCount >= 3) {
        data.dhtZones[i].ok = false;
      }
    }
    yield();
  }
}

void readGasSensor() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(PIN_GAS_AO);
    delayMicroseconds(180);
  }
  data.gasAdcRaw = (int)(sum / 16);

  if (data.gasAdcEma <= 0.1f) data.gasAdcEma = (float)data.gasAdcRaw;
  else                        data.gasAdcEma = 0.25f * data.gasAdcRaw + 0.75f * data.gasAdcEma;

  data.gasVoltage    = (data.gasAdcEma / 4095.0f) * 3.3f;
  data.gasPreheating = (millis() - bootMs < GAS_PREHEAT_MS);

  if (data.gasPreheating)                      data.gasStatus = "PREHEAT";
  else if (data.gasAdcEma >= cfg.gasDangerAdc) data.gasStatus = "BAHAYA";
  else if (data.gasAdcEma >= cfg.gasWarnAdc)   data.gasStatus = "WASPADA";
  else                                         data.gasStatus = "AMAN";
}

float measureSinglePingCm() {
  digitalWrite(PIN_US_TRIG, LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_US_TRIG, HIGH);
  delayMicroseconds(20); // 20 us kompatibel JSN-SR04T & HC-SR04
  digitalWrite(PIN_US_TRIG, LOW);

  unsigned long durUs = pulseIn(PIN_US_ECHO, HIGH, 25000UL);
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

  const int SAMPLES = 7;
  float vals[SAMPLES];
  int validCount = 0;

  for (int i = 0; i < SAMPLES; i++) {
    float d = measureSinglePingCm();
    if (!isnan(d)) vals[validCount++] = d;
    delay(30);
    webServer.handleClient(); // Jaga UI browser HP tetap responsif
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
  data.waterDistCm   = medianCm;
  data.waterSensorOk = true;

  float span = cfg.tankEmptyCm - cfg.tankFullCm;
  if (span > 1.0f) {
    float pct = ((cfg.tankEmptyCm - medianCm) / span) * 100.0f;
    data.waterPct = constrain(pct, 0.0f, 100.0f);
  } else {
    data.waterPct = 0.0f;
  }
}

void computeMetrics() {
  int maxZones = DHT4_INSIDE_COOP ? 4 : 3;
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

#if DS18_INCLUDE_IN_COOP_AVG
  if (data.dsOk) {
    tSum += data.dsTemp; tCnt++;
    if (data.dsTemp < tMin) tMin = data.dsTemp;
    if (data.dsTemp > tMax) tMax = data.dsTemp;
  }
#endif

  if (tCnt > 0) {
    data.tempCoopAvg = tSum / tCnt;
    data.tempCoopMax = tMax;
    data.tempDelta   = (tCnt > 1) ? (tMax - tMin) : 0.0f;
  } else if (data.dsOk) {
    // Fallback terakhir ke probe DS18B20 jika keempat DHT11 gagal bersamaan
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

  // Hitung THI (Temperature-Humidity Index untuk ayam petelur)
  if (!isnan(data.tempCoopAvg) && data.anyHumOk) {
    float T  = data.tempCoopAvg;
    float RH = data.humCoopAvg;
    data.thi = (1.8f * T + 32.0f) - (0.55f - 0.0055f * RH) * (1.8f * T - 26.0f);

    if (data.thi >= 76.0f || T >= 30.5f)      data.thermalStatus = "HEAT_STRESS";
    else if (data.thi >= 72.0f || T >= 28.0f) data.thermalStatus = "WASPADA";
    else if (T < 18.0f)                       data.thermalStatus = "DINGIN";
    else                                      data.thermalStatus = "NYAMAN";
  } else if (!isnan(data.tempCoopAvg)) {
    data.thi = NAN;
    data.thermalStatus = (data.tempCoopAvg >= 30.0f) ? "HEAT_STRESS" :
                         (data.tempCoopAvg >= 28.0f) ? "WASPADA" : "NYAMAN";
  } else {
    data.thi = NAN;
    data.thermalStatus = "SENSOR_ERROR";
  }
}
