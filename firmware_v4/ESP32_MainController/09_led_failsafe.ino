/*
 * ============================================================================
 * MODUL 09 - EVALUATOR FAILSAFE BITMASK & LED STATUS/PERINGATAN D23 (v4.1)
 * ============================================================================
 * Pola Indikator LED pada Pin D23 (Non-Blocking, Core 1):
 *   1. Localhost ON + Semua Sehat        : NYALA SOLID terus-menerus
 *   2. Localhost ON + Ada Fault/Warning  : SOLID + kedip singkat (800ms ON / 200ms OFF)
 *   3. Localhost OFF + FAILSAFE KRITIS   : KEDIP CEPAT DARURAT (150ms ON / 150ms OFF)
 *   4. Localhost OFF + Sensor Putus      : KEDIP PERINGATAN 1 Hz (500ms ON / 500ms OFF)
 *   5. Localhost OFF + Semua Sehat       : MATI (OFF)
 * ============================================================================
 */

static void writeLedRaw(bool on) {
  digitalWrite(PIN_LED_STATUS, (LED_ACTIVE_HIGH ? on : !on) ? HIGH : LOW);
}

void initStatusLed() {
  pinMode(PIN_LED_STATUS, OUTPUT);
  // Kedip uji 2x cepat saat power-on untuk memastikan LED fisik normal
  for (int i = 0; i < 2; i++) {
    writeLedRaw(true);  delay(90);
    writeLedRaw(false); delay(90);
  }
}

// Dipanggil dengan xStateMutex SUDAH dipegang!
void evaluateSystemFaultsLocked() {
  uint16_t mask = (health.faultMask & FAULT_RESET_ABNORMAL);

  if (!data.dhtZones[0].ok) mask |= FAULT_DHT1;
  if (!data.dhtZones[1].ok) mask |= FAULT_DHT2;
  if (!data.dhtZones[2].ok) mask |= FAULT_DHT3;
  if (!data.dhtZones[3].ok) mask |= FAULT_DHT4;
  if (!data.dsOk)           mask |= FAULT_DS18B20;
  if (cfg.usEnabled && !data.waterSensorOk) mask |= FAULT_ULTRASONIC;

  if (isnan(data.tempCoopAvg)) mask |= FAULT_ALL_TEMP_LOST;
  if (act.waterPumpFault)      mask |= FAULT_WATER_PUMP;

#if USE_ARDUINO_SLAVE
  if ((millis() - bootMs > 15000UL) && !act.arduinoOnline) {
    mask |= FAULT_ARDUINO_COMM;
  }
#endif

  if ((!isnan(data.thi) && data.thi >= 78.0f) || (!isnan(data.tempCoopAvg) && data.tempCoopAvg >= 32.0f)) {
    mask |= FAULT_EXTREME_HEAT;
  }
  if (cfg.gasEnabled && !data.gasPreheating && data.gasAdcEma >= cfg.gasDangerAdc) {
    mask |= FAULT_GAS_DANGER;
  }

  health.faultMask = mask;
}

void updateStatusLed() {
  uint16_t mask = FAULT_NONE;
  bool     apOn = false;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  mask = health.faultMask;
  apOn = apState.apActive;
  xSemaphoreGive(xStateMutex);

  bool hasCritical  = ((mask & CRITICAL_FAULT_MASK) != 0);
  bool hasSensorWrn = ((mask & (SENSOR_WARNING_MASK | FAULT_ARDUINO_COMM)) != 0);
  unsigned long now = millis();

  if (apOn) {
    if (!hasCritical && !hasSensorWrn) {
      writeLedRaw(true);
    } else {
      writeLedRaw((now % 1000UL) < 800UL);
    }
    return;
  }

  if (hasCritical) {
    writeLedRaw((now % 300UL) < 150UL);
  } else if (hasSensorWrn) {
    writeLedRaw((now % 1000UL) < 500UL);
  } else {
    writeLedRaw(false);
  }
}

String formatFaultSummaryFromMask(uint16_t mask) {
  if (mask == FAULT_NONE) return "OK";
  String s = "";
  auto add = [&](uint16_t bit, const char* label) {
    if (mask & bit) {
      if (s.length() > 0) s += ",";
      s += label;
    }
  };
  add(FAULT_DHT1,           "DHT1");
  add(FAULT_DHT2,           "DHT2");
  add(FAULT_DHT3,           "DHT3");
  add(FAULT_DHT4,           "DHT4");
  add(FAULT_DS18B20,        "DS18B20");
  add(FAULT_ULTRASONIC,     "ULTRASONIK");
  add(FAULT_ALL_TEMP_LOST,  "ALL_TEMP_LOST");
  add(FAULT_WATER_PUMP,     "PUMP_FAULT");
  add(FAULT_ARDUINO_COMM,   "ARDUINO_NO_ACK");
  add(FAULT_EXTREME_HEAT,   "EXTREME_HEAT");
  add(FAULT_GAS_DANGER,     "GAS_DANGER");
  add(FAULT_RESET_ABNORMAL, "ABNORMAL_RESET");
  return s;
}

String formatFaultSummary() {
  uint16_t mask = FAULT_NONE;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  mask = health.faultMask;
  xSemaphoreGive(xStateMutex);
  return formatFaultSummaryFromMask(mask);
}
