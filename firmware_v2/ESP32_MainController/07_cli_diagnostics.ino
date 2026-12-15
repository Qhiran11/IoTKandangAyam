/*
 * ============================================================================
 * MODUL 07 — DIAGNOSTIK SERIAL MONITOR & CLI KALIBRASI
 * ============================================================================
 * Perintah tersedia (Serial Monitor 115200 bps, Line Ending: Newline):
 *   - STATUS      : Tampilkan pembacaan seluruh sensor & status aktuator
 *   - RESET_FAULT : Lepas lockout darurat pompa air minum (PUMP_FAULT)
 *   - SEND_NOW    : Paksa kirim telemetri HTTPS ke banuamanu.id segera
 *   - RESET_WIFI  : Hapus kredensial Wi-Fi tersimpan & buka ulang Captive Portal
 * ============================================================================
 */

void printStatusToSerial() {
  Serial.println("\n---------------- STATUS KANDANG BANUAMANU ----------------");
  Serial.printf("Device: %s | Mode: %s | WiFi: %s | Arduino: %s\n",
                cfg.deviceId,
                cfg.autoMode ? "AUTO" : "MANUAL",
                WiFi.status() == WL_CONNECTED ? "OK" : "OFFLINE",
                act.arduinoOnline ? "OK" : "NO_ACK");
  Serial.printf("DS18B20 -> Z1:%.2f | Z2:%.2f | Z3:%.2f | Air/Luar:%.2f | Avg:%.2f C (dT:%.2f)\n",
                data.t1, data.t2, data.t3, data.t4, data.tempCoopAvg, data.tempDelta);
  Serial.printf("DHT22   -> Suhu:%.1f C | RH:%.1f%% | THI:%.1f [%s]\n",
                data.dhtTemp, data.dhtHum, data.thi, data.thermalStatus.c_str());
  Serial.printf("Gas MQ  -> ADC:%.0f (%.2fV) [%s]\n",
                data.gasAdcEma, data.gasVoltage, data.gasStatus.c_str());
  Serial.printf("Air Mnm -> Jarak:%.1f cm | Level:%.1f%% | Float:%s | Fault:%s\n",
                data.waterDistCm, data.waterPct,
                data.floatSwitchFull ? "PENUH" : "OK",
                act.waterPumpFault ? act.waterFaultReason.c_str() : "NONE");
  Serial.printf("Relays  -> R1(Mist):%d | R2(Fan):%d | R3(Air):%d | R4(Lampu):%d\n",
                act.r1Mist, act.r2Fan, act.r3Water, act.r4Light);
  Serial.println("----------------------------------------------------------");
}

void handleSerialCli() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();

  if (cmd == "STATUS") {
    printStatusToSerial();
  } else if (cmd == "RESET_FAULT") {
    act.waterPumpFault = false;
    act.waterFaultReason = "";
    Serial.println("[CLI] Lockout pompa air minum di-reset.");
  } else if (cmd == "RESET_WIFI") {
    Serial.println("[CLI] Mereset pengaturan Wi-Fi...");
#if USE_WIFI_MANAGER
    WiFiManager wm;
    wm.resetSettings();
#endif
    delay(500);
    ESP.restart();
  } else if (cmd == "SEND_NOW") {
    sendTelemetryAndSyncConfig();
  } else if (cmd.length() > 0) {
    Serial.println("[CLI] Perintah tersedia: STATUS | RESET_FAULT | SEND_NOW | RESET_WIFI");
  }
}
