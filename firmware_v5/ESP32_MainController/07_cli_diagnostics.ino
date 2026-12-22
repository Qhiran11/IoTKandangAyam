/*
 * ============================================================================
 * MODUL 07 - SERIAL MONITOR AUTO-PRINT & CLI NON-BLOCKING (v5.0 — TANPA GAS)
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

  char clkStr[12] = "--:--:--";
  int minsDummy = 0;
  getLocalClockFormatted(clkStr, sizeof(clkStr), minsDummy);

  Serial.println("\n================ BANUAMANU SMART COOP v5.0 (RTOS) ================");
  Serial.printf("Device : %s | Mode: %s | Jam: %s (%s, UTC%+d)\n",
                s.cfg.deviceId, s.cfg.autoMode ? "AUTO" : "MANUAL",
                clkStr, s.clk.source, s.cfg.gmtOffsetHr);
  Serial.printf("Uptime : %lu dtk | Boot #%lu (%s) | Heap: %u B\n",
                millis() / 1000UL, (unsigned long)s.health.bootCount,
                s.health.lastResetReason, (unsigned)ESP.getFreeHeap());
  Serial.printf("Health : Mask=0x%04X | %s | LED D%d: %s\n",
                s.health.faultMask, formatFaultSummaryFromMask(s.health.faultMask).c_str(),
                PIN_LED_STATUS, getLedPatternLabel(s.health.faultMask, s.apState.apActive));

  if (s.apState.apActive) {
    Serial.printf("LocalAP: ON (IP: %s | Smart Sisa: %lu dtk | HP: %u)\n",
                  WiFi.softAPIP().toString().c_str(), (unsigned long)remSec, s.apState.apClients);
  } else {
    Serial.printf("LocalAP: OFF (Tekan Push Button D%d -> ON %u dtk Smart Timer)\n",
                  PIN_BTN_LOCALHOST, s.cfg.apDurationSec);
  }

  Serial.printf("--- TABEL SENSOR INDEPENDEN (Offset T=%+.1fC, RH=%+.1f%%) ---\n",
                s.cfg.dhtTempOffset, s.cfg.dhtHumOffset);
  for (int i = 0; i < 4; i++) {
    if (s.data.dhtZones[i].ok) {
      Serial.printf("  [%d] Suhu %d (DHT22 D%d) : %.1f C | %.1f %%RH [OK]\n",
                    i + 1, i + 1, DHT_PINS[i], s.data.dhtZones[i].temp, s.data.dhtZones[i].hum);
    } else {
      Serial.printf("  [%d] Suhu %d (DHT22 D%d) : ERROR (gagal=%u)\n",
                    i + 1, i + 1, DHT_PINS[i], s.data.dhtZones[i].failCount);
    }
  }
  if (s.data.dsOk) {
    Serial.printf("  [5] Suhu 5 Waterproof (D%d, %s): %.2f C [OK]\n",
                  PIN_DS18_WATERPROOF, s.cfg.ds18InCoopAvg ? "Kandang" : "Air Minum", s.data.dsTemp);
  } else {
    Serial.printf("  [5] Suhu 5 Waterproof (D%d): ERROR (gagal=%u)\n",
                  PIN_DS18_WATERPROOF, s.data.dsFailCount);
  }
  if (!s.cfg.usEnabled) {
    Serial.printf("  [6] Sensor Jarak (D%d/D%d): DISABLED | Float D%d=%s\n",
                  PIN_US_TRIG, PIN_US_ECHO, PIN_FLOAT_FULL,
                  s.data.floatSwitchFull ? "PENUH" : "BELUM");
  } else if (s.data.waterSensorOk) {
    Serial.printf("  [6] Sensor Jarak (D%d/D%d): %.1f cm (%.1f%%) | Siklus=%u/%u/jam | Fault=%s\n",
                  PIN_US_TRIG, PIN_US_ECHO, s.data.waterDistCm, s.data.waterPct,
                  s.act.pumpCyclesThisHour, s.cfg.pumpMaxPerHour,
                  s.act.waterPumpFault ? s.act.waterFaultReason : "OK");
  } else {
    Serial.printf("  [6] Sensor Jarak (D%d/D%d): ERROR (gagal=%u)\n",
                  PIN_US_TRIG, PIN_US_ECHO, s.data.usFailCount);
  }

  Serial.print("Iklim  : Avg=");
  if (!isnan(s.data.tempCoopAvg)) Serial.printf("%.1fC", s.data.tempCoopAvg); else Serial.print("ERR");
  Serial.print(" | RH=");
  if (s.data.anyHumOk) Serial.printf("%.1f%%", s.data.humCoopAvg); else Serial.print("ERR");
  Serial.print(" | THI=");
  if (!isnan(s.data.thi)) Serial.printf("%.1f", s.data.thi); else Serial.print("ERR");
  Serial.printf(" [%s] | Jadwal Lampu: %02u:%02u-%02u:%02u\n",
                s.data.thermalStatus,
                s.cfg.lightStartMin / 60, s.cfg.lightStartMin % 60,
                s.cfg.lightEndMin / 60,   s.cfg.lightEndMin % 60);

  Serial.printf("Relays : Mist[R%u]=%d | Fan[R%u]=%d | Pump[R%u]=%d | Light[R%u]=%d | Inv=[%d,%d,%d,%d] | Ard=%s\n",
                s.cfg.chMist, s.act.r1Mist,
                s.cfg.chFan, s.act.r2Fan,
                s.cfg.chWater, s.act.r3Water,
                s.cfg.chLight, s.act.r4Light,
                s.cfg.invR1, s.cfg.invR2, s.cfg.invR3, s.cfg.invR4,
                s.act.arduinoOnline ? "ONLINE" : "OFFLINE");
  Serial.println("==================================================================");
}

void serviceSerialAutoMonitor() {
  if (autoMonitorPaused) return;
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
