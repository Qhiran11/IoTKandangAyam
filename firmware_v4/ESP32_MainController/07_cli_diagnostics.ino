/*
 * ============================================================================
 * MODUL 07 - SERIAL MONITOR AUTO-PRINT & CLI NON-BLOCKING (v4.1)
 * ============================================================================
 * 100% dikendalikan oleh 1 baris sakelar di config.h:
 *   #define ENABLE_SERIAL_DEBUG      -> Aktif penuh (Auto-Print + CLI)
 *   // #define ENABLE_SERIAL_DEBUG   -> MATI TOTAL (0 byte flash, 0 beban CPU!)
 * Upgrade v4.1:
 *   - Membaca Serial per-karakter (hilangkan Serial.readStringUntil 1000ms freeze!).
 *   - Auto-print otomatis jeda saat Localhost AP aktif agar beban makin ringan.
 *   - Seluruh teks menggunakan ASCII murni.
 * ============================================================================
 */

#ifdef ENABLE_SERIAL_DEBUG

static unsigned long lastAutoPrintMs   = 0;
static bool          autoMonitorPaused = false;
static char          cliBuf[64];
static uint8_t       cliIdx            = 0;

static const char* getLedPatternLabel(uint16_t mask, bool apOn) {
  bool critical = (mask & CRITICAL_FAULT_MASK) != 0;
  bool warning  = (mask & (SENSOR_WARNING_MASK | FAULT_ARDUINO_COMM)) != 0;
  if (apOn) {
    if (!critical && !warning) return "NYALA_SOLID (LOCALHOST ON)";
    return "SOLID_KEDIP_800/200ms (AP ON + FAULT/WARNING)";
  }
  if (critical) return "KEDIP_CEPAT_150ms (FAILSAFE KRITIS)";
  if (warning)  return "KEDIP_1Hz_500ms (SENSOR/COMM WARNING)";
  return "MATI (STANDBY NORMAL)";
}

void printStatusToSerial() {
  SystemSnapshot s;
  captureSnapshot(s);

  long remDiff = (long)(s.apState.apDeadlineMs - millis());
  uint32_t remSec = (s.apState.apActive && remDiff > 0) ? (uint32_t)(remDiff / 1000L) : 0;

  Serial.println("\n================ BANUAMANU SMART COOP v4.1 (RTOS) ================");
  Serial.printf("Device : %s | Mode: %s | Up: %lu dtk | Heap: %u B\n",
                s.cfg.deviceId, s.cfg.autoMode ? "AUTO" : "MANUAL",
                millis() / 1000UL, (unsigned)ESP.getFreeHeap());
  Serial.printf("Boot   : #%lu | Reset: %s | Abnormal: %lu\n",
                (unsigned long)s.health.bootCount,
                s.health.lastResetReason,
                (unsigned long)s.health.abnormalResetCnt);
  Serial.printf("Health : Mask=0x%04X | %s\n",
                s.health.faultMask, formatFaultSummaryFromMask(s.health.faultMask).c_str());
  Serial.printf("LED D%d: %s\n", PIN_LED_STATUS,
                getLedPatternLabel(s.health.faultMask, s.apState.apActive));

  if (s.apState.apActive) {
    Serial.printf("LocalAP: ON (IP: %s | Smart Sisa: %lu dtk | Client: %u)\n",
                  WiFi.softAPIP().toString().c_str(),
                  (unsigned long)remSec, s.apState.apClients);
  } else {
    Serial.printf("LocalAP: OFF (Tekan Push Button D%d -> ON %u dtk Smart Timer)\n",
                  PIN_BTN_LOCALHOST, s.cfg.apDurationSec);
  }
  Serial.printf("WiFiSTA: %s | IP: %s | RSSI: %d dBm | Cloud: %s\n",
                (WiFi.status() == WL_CONNECTED) ? "TERHUBUNG" : "OFFLINE",
                (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString().c_str() : "-",
                (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0,
                s.cfg.cloudEnabled ? "ON" : "OFF");

  Serial.printf("--- 4x DHT22 (Offset T=%+.1fC, RH=%+.1f%%) ---\n",
                s.cfg.dhtTempOffset, s.cfg.dhtHumOffset);
  for (int i = 0; i < 4; i++) {
    if (s.data.dhtZones[i].ok) {
      Serial.printf("  DHT%d [D%d]: %.1f C | %.1f %%RH\n",
                    i + 1, DHT_PINS[i], s.data.dhtZones[i].temp, s.data.dhtZones[i].hum);
    } else {
      Serial.printf("  DHT%d [D%d]: ERROR (gagal=%u)\n",
                    i + 1, DHT_PINS[i], s.data.dhtZones[i].failCount);
    }
  }

  if (s.data.dsOk) {
    bool warnAir = (!s.cfg.ds18InCoopAvg && s.data.dsTemp >= s.cfg.waterTempWarnC);
    Serial.printf("DS18B20 [D%d] (%s): %.2f C%s\n",
                  PIN_DS18_WATERPROOF,
                  s.cfg.ds18InCoopAvg ? "KANDANG" : "AIR_MINUM",
                  s.data.dsTemp,
                  warnAir ? " [AIR HANGAT!]" : "");
  } else {
    Serial.printf("DS18B20 [D%d]: ERROR (gagal=%u)\n",
                  PIN_DS18_WATERPROOF, s.data.dsFailCount);
  }

  Serial.print("Iklim  : Avg=");
  if (!isnan(s.data.tempCoopAvg)) Serial.printf("%.1fC", s.data.tempCoopAvg); else Serial.print("ERR");
  Serial.print(" | Max=");
  if (!isnan(s.data.tempCoopMax)) Serial.printf("%.1fC", s.data.tempCoopMax); else Serial.print("ERR");
  Serial.printf(" | dT=%.1fC | RH=", s.data.tempDelta);
  if (s.data.anyHumOk) Serial.printf("%.1f%%", s.data.humCoopAvg); else Serial.print("ERR");
  Serial.print(" | THI=");
  if (!isnan(s.data.thi)) Serial.printf("%.1f", s.data.thi); else Serial.print("ERR");
  Serial.printf(" [%s]\n", s.data.thermalStatus);

  if (s.cfg.gasEnabled) {
    Serial.printf("Gas D%d: Raw=%d | EMA=%.0f | %.2fV | Status=%s (Warn>%d Danger>%d)\n",
                  PIN_GAS_AO, s.data.gasAdcRaw, s.data.gasAdcEma, s.data.gasVoltage,
                  s.data.gasStatus, s.cfg.gasWarnAdc, s.cfg.gasDangerAdc);
  } else {
    Serial.printf("Gas D%d: DISABLED\n", PIN_GAS_AO);
  }

  if (!s.cfg.usEnabled) {
    Serial.printf("Air D%d/%d: DISABLED | Float D%d=%s\n",
                  PIN_US_TRIG, PIN_US_ECHO, PIN_FLOAT_FULL,
                  s.data.floatSwitchFull ? "PENUH" : "BELUM");
  } else if (s.data.waterSensorOk) {
    Serial.printf("Air D%d/%d: %.1f cm (%.1f%%) | Kalib=%.1f..%.1f cm | Siklus=%u/%u/jam | Float=%s | Fault=%s\n",
                  PIN_US_TRIG, PIN_US_ECHO,
                  s.data.waterDistCm, s.data.waterPct,
                  s.cfg.tankFullCm, s.cfg.tankEmptyCm,
                  s.act.pumpCyclesThisHour, s.cfg.pumpMaxPerHour,
                  s.data.floatSwitchFull ? "PENUH" : "BELUM",
                  s.act.waterPumpFault ? s.act.waterFaultReason : "OK");
  } else {
    Serial.printf("Air D%d/%d: ERROR (gagal=%u, min=%.1fcm) | Fault=%s\n",
                  PIN_US_TRIG, PIN_US_ECHO, s.data.usFailCount, s.cfg.usMinValidCm,
                  s.act.waterPumpFault ? s.act.waterFaultReason : "SENSOR_ERR");
  }

  Serial.printf("Relays : Mist[R%u]=%d | Fan[R%u]=%d | Pump[R%u]=%d | Light[R%u]=%d | Ard(RX%d/TX%d)=%s\n",
                s.cfg.chMist, s.act.r1Mist,
                s.cfg.chFan, s.act.r2Fan,
                s.cfg.chWater, s.act.r3Water,
                s.cfg.chLight, s.act.r4Light,
                PIN_UART_RX2, PIN_UART_TX2,
                s.act.arduinoOnline ? "ONLINE" : "OFFLINE");
  Serial.println("==================================================================");
}

void serviceSerialAutoMonitor() {
  if (autoMonitorPaused) return;

  // Hemat beban CPU saat Localhost AP sedang aktif melayani HP!
  bool apOn = false;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  apOn = apState.apActive;
  xSemaphoreGive(xStateMutex);
  if (apOn) return;

  unsigned long now = millis();
  if (now - lastAutoPrintMs >= SERIAL_AUTO_PRINT_MS) {
    lastAutoPrintMs = now;
    printStatusToSerial();
  }
}

static void executeCliCommand(const char* raw) {
  String cmd = String(raw);
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;

  if (cmd == "STATUS") {
    printStatusToSerial();
  } else if (cmd == "JSON") {
    Serial.println(buildTelemetryJson(true));
  } else if (cmd == "AP_ON") {
    postNetCommand(NET_CMD_AP_START, "SERIAL_CLI");
  } else if (cmd == "AP_OFF") {
    postNetCommand(NET_CMD_AP_STOP, "SERIAL_CLI");
  } else if (cmd == "PAUSE") {
    autoMonitorPaused = !autoMonitorPaused;
    Serial.printf("[CLI] Auto-print Serial: %s\n", autoMonitorPaused ? "PAUSED" : "AKTIF");
  } else if (cmd == "RESET_FAULT") {
    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    act.waterPumpFault      = false;
    act.waterFaultReason[0] = '\0';
    act.pumpCyclesThisHour  = 0;
    health.faultMask       &= (uint16_t)(~FAULT_RESET_ABNORMAL);
    xSemaphoreGive(xStateMutex);
    gForceControlEval = true;
    gForceRelaySync   = true;
    Serial.println("[CLI] Fault pompa & alert reset telah dibersihkan.");
  } else if (cmd == "FACTORY") {
    applyFactoryDefaults();
    gForceControlEval = true;
    gForceRelaySync   = true;
    Serial.println("[CLI] Default pabrik dipulihkan (Wi-Fi/API Key aman).");
  } else if (cmd == "SEND_NOW") {
    postNetCommand(NET_CMD_CLOUD_SEND_NOW, "SERIAL_CLI");
    Serial.println("[CLI] Permintaan kirim Cloud HTTPS diantrekan ke Core 0.");
  } else {
    Serial.println("[CLI] Perintah: STATUS | JSON | AP_ON | AP_OFF | PAUSE | RESET_FAULT | FACTORY | SEND_NOW");
  }
}

void handleSerialCli() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      cliBuf[cliIdx] = '\0';
      if (cliIdx > 0) executeCliCommand(cliBuf);
      cliIdx = 0;
    } else if (cliIdx < sizeof(cliBuf) - 1) {
      cliBuf[cliIdx++] = c;
    } else {
      cliIdx = 0;
    }
  }
}

#else

void printStatusToSerial() {}
void serviceSerialAutoMonitor() {}
void handleSerialCli() {}

#endif
