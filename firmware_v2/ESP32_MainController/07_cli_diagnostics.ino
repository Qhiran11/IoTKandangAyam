/*
 * ============================================================================
 * MODUL 07 — DIAGNOSTIK SERIAL MONITOR & CLI KALIBRASI (USB / OTG TERMINAL)
 * ============================================================================
 */

void printStatusToSerial() {
  Serial.println("\n============== BANUAMANU COOP v2.1 (4xDHT11 + 1xDS18B20) ==============");
  Serial.printf("AP HP: http://%s | STA: %s | Mode: %s | Arduino: %s\n",
                WiFi.softAPIP().toString().c_str(),
                WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "OFFLINE",
                cfg.autoMode ? "AUTO" : "MANUAL",
                act.arduinoOnline ? "OK" : "NO_ACK");
  for (int i = 0; i < 4; i++) {
    Serial.printf("DHT11 #%d (D%d) -> ", i + 1, DHT_PINS[i]);
    if (data.dhtZones[i].ok) Serial.printf("%.1f C | %.1f%%\n", data.dhtZones[i].temp, data.dhtZones[i].hum);
    else                     Serial.println("ERROR / TIDAK TERDETEKSI");
  }
  Serial.printf("DS18B20 (D%d)  -> ", PIN_DS18_WATERPROOF);
  if (data.dsOk) Serial.printf("%.2f C\n", data.dsTemp);
  else           Serial.println("ERROR (Cek pull-up 4.7kΩ!)");

  Serial.printf("Iklim Avg     -> Suhu: %.1f C (dT: %.1f) | RH: %.1f%% | THI: %.1f [%s]\n",
                data.tempCoopAvg, data.tempDelta, data.humCoopAvg, data.thi, data.thermalStatus.c_str());
  Serial.printf("Gas MQ (D32)  -> ADC: %.0f (%.2fV) [%s]\n",
                data.gasAdcEma, data.gasVoltage, data.gasStatus.c_str());
  Serial.printf("Air Minum     -> Jarak: %.1f cm | Level: %.1f%% | Fault: %s\n",
                data.waterDistCm, data.waterPct,
                act.waterPumpFault ? act.waterFaultReason.c_str() : "NONE");
  Serial.printf("Relay 1-4     -> R1(Mist):%d | R2(Kipas):%d | R3(Air):%d | R4(Lampu):%d\n",
                act.r1Mist, act.r2Fan, act.r3Water, act.r4Light);
  Serial.println("=======================================================================");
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
  } else if (cmd == "RESET_FAULT") {
    act.waterPumpFault = false;
    act.waterFaultReason = "";
    Serial.println("[CLI] Lockout pompa air minum di-reset.");
  } else if (cmd == "SEND_NOW") {
    sendTelemetryAndSyncConfig();
  } else if (cmd.length() > 0) {
    Serial.println("[CLI] Perintah: STATUS | JSON | RESET_FAULT | SEND_NOW");
  }
}
