/*
 * ============================================================================
 * MODUL 07 - SERIAL MONITOR AUTO-PRINT & CLI (NOL-BEBAN SAAT DEBUG OFF!)
 * ============================================================================
 * Dikontrol penuh oleh 1 baris "#define ENABLE_SERIAL_DEBUG" di config.h!
 * Saat baris tersebut dikomentari ("//"), seluruh modul ini kosong total
 * sehingga tidak memakan CPU, RAM, maupun waktu UART USB.
 * ============================================================================
 */

#ifdef ENABLE_SERIAL_DEBUG

static bool serialAutoPrintEnabled = true;
static unsigned long lastAutoPrintMs = 0;

void printStatusToSerial() {
  Serial.println("\n================ BANUAMANU COOP v3.0 (PATOKAN Esp32_1) ================");
  Serial.printf("AP HP : %s (%lu dtk) | STA: %s | Mode: %s | ARD: %s\n",
                apState.apActive ? "ON (192.168.4.1)" : "OFF (Hemat Daya)",
                (unsigned long)getHotspotRemainingSec(),
                WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "OFFLINE",
                cfg.autoMode ? "AUTO" : "MANUAL",
                act.arduinoOnline ? "OK" : "NO_ACK");

  for (int i = 0; i < 4; i++) {
    Serial.printf("DHT #%d (D%d)  -> ", i + 1, DHT_PINS[i]);
    if (data.dhtZones[i].ok) Serial.printf("%.1f C | %.1f%%\n", data.dhtZones[i].temp, data.dhtZones[i].hum);
    else                     Serial.println("ERROR / TIDAK TERDETEKSI");
  }

  Serial.printf("DS18B20 (D%d) -> ", PIN_DS18_WATERPROOF);
  if (data.dsOk) Serial.printf("%.2f C\n", data.dsTemp);
  else           Serial.println("ERROR (Cek kabel & pull-up 4.7kOhm!)");

  Serial.printf("Iklim Avg    -> Suhu: %.1f C (dT: %.1f) | RH: %.1f%% | THI: %.1f [%s]\n",
                data.tempCoopAvg, data.tempDelta, data.humCoopAvg, data.thi,
                data.thermalStatus.c_str());
  Serial.printf("Gas MQ (D32) -> ADC: %.0f (%.2fV) [%s]\n",
                data.gasAdcEma, data.gasVoltage, data.gasStatus.c_str());
  Serial.printf("Air Minum    -> Jarak: %.1f cm | Level: %.1f%% | Fault: %s\n",
                data.waterDistCm, data.waterPct,
                act.waterPumpFault ? act.waterFaultReason.c_str() : "NONE");
  Serial.printf("Relay 1-4    -> R1(Mist):%d | R2(Kipas):%d | R3(Air):%d | R4(Lampu):%d\n",
                act.r1Mist, act.r2Fan, act.r3Water, act.r4Light);
  Serial.println("=======================================================================");
}

void serviceSerialAutoMonitor() {
  if (!serialAutoPrintEnabled) return;
  unsigned long now = millis();
  if (now - lastAutoPrintMs >= SERIAL_AUTO_PRINT_MS) {
    lastAutoPrintMs = now;
    printStatusToSerial();
  }
}

void handleSerialCli() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();

  if (cmd == "STATUS") {
    printStatusToSerial();
  } else if (cmd == "JSON") {
    Serial.println(buildTelemetryJson(true));
  } else if (cmd == "AP_ON") {
    startHotspot("CLI_MANUAL", AP_INITIAL_TIMEOUT_SEC);
  } else if (cmd == "AP_OFF") {
    stopHotspot("CLI_MANUAL");
  } else if (cmd == "PAUSE") {
    serialAutoPrintEnabled = !serialAutoPrintEnabled;
    Serial.printf("[CLI] Auto-print Serial: %s\n", serialAutoPrintEnabled ? "ON" : "PAUSED");
  } else if (cmd == "RESET_FAULT") {
    act.waterPumpFault = false;
    act.waterFaultReason = "";
    Serial.println("[CLI] Lockout pompa air minum di-reset.");
  } else if (cmd == "SEND_NOW") {
    sendTelemetryAndSyncConfig();
  } else if (cmd.length() > 0) {
    Serial.println("[CLI] Perintah: STATUS | JSON | AP_ON | AP_OFF | PAUSE | RESET_FAULT | SEND_NOW");
  }
}

#else

// Saat ENABLE_SERIAL_DEBUG dimatikan ("//"): fungsi kosong -> 0 beban CPU & RAM!
void printStatusToSerial() {}
void serviceSerialAutoMonitor() {}
void handleSerialCli() {}

#endif
