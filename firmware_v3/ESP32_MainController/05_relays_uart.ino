/*
 * ============================================================================
 * MODUL 05 - EKSEKUSI RELAY & KOMUNIKASI UART2 KE ARDUINO (v3.0)
 * ============================================================================
 * Mendukung:
 *   - Dual-MCU protokol Atomic ("SET:a,b,c,d") -> Arduino_RelayController.ino
 *   - Dual-MCU protokol Legacy ("R1:1", ...)   -> ArduinoUno.ino lama
 *   - Single-ESP32 langsung ke modul relay     -> USE_ARDUINO_SLAVE = false
 * ============================================================================
 */

void applyRelays(bool forceSend) {
  static bool prevR1 = false, prevR2 = false, prevR3 = false, prevR4 = false;
  static bool initialized = false;

  bool changed = (!initialized ||
                  act.r1Mist  != prevR1 ||
                  act.r2Fan   != prevR2 ||
                  act.r3Water != prevR3 ||
                  act.r4Light != prevR4);

  if (!changed && !forceSend) return;

  prevR1 = act.r1Mist;
  prevR2 = act.r2Fan;
  prevR3 = act.r3Water;
  prevR4 = act.r4Light;
  initialized = true;

#if USE_ARDUINO_SLAVE
  #if UART_USE_ATOMIC_PROTOCOL
    char cmd[24];
    snprintf(cmd, sizeof(cmd), "SET:%d,%d,%d,%d",
             act.r1Mist ? 1 : 0, act.r2Fan ? 1 : 0,
             act.r3Water ? 1 : 0, act.r4Light ? 1 : 0);
    sendToArduino(String(cmd));
  #else
    // Format perintah sesuai patokan Esp32_1.ino & ArduinoUno.ino ("R1:1".."R4:0")
    // Jeda 25 ms + poll agar Arduino Uno sempat mengirim balasan "OK:Rx:y" tanpa tabrakan
    sendToArduino(act.r1Mist  ? "R1:1" : "R1:0"); delay(25); pollArduinoSerial();
    sendToArduino(act.r2Fan   ? "R2:1" : "R2:0"); delay(25); pollArduinoSerial();
    sendToArduino(act.r3Water ? "R3:1" : "R3:0"); delay(25); pollArduinoSerial();
    sendToArduino(act.r4Light ? "R4:1" : "R4:0"); delay(25); pollArduinoSerial();
  #endif
#else
  auto writePin = [](int pin, bool on) {
    digitalWrite(pin, (DIRECT_RELAY_ACTIVE_LOW ? !on : on) ? HIGH : LOW);
  };
  writePin(DIRECT_RELAY1_PIN, act.r1Mist);
  writePin(DIRECT_RELAY2_PIN, act.r2Fan);
  writePin(DIRECT_RELAY3_PIN, act.r3Water);
  writePin(DIRECT_RELAY4_PIN, act.r4Light);
#endif
}

void sendToArduino(const String& cmd) {
#if USE_ARDUINO_SLAVE
  Serial2.println(cmd);
#else
  (void)cmd;
#endif
}

void pollArduinoSerial() {
#if USE_ARDUINO_SLAVE
  static String rxBuf = "";
  while (Serial2.available() > 0) {
    char c = (char)Serial2.read();
    if (c == '\n') {
      rxBuf.trim();
      if (rxBuf.length() > 0) {
        act.arduinoOnline = true;
        act.lastArduinoPongMs = millis();
        if (rxBuf.startsWith("ERR:") || rxBuf.startsWith("SAFETY:")) {
          DBG_PRINT("[ARDUINO][ALERT] ");
          DBG_PRINTLN(rxBuf);
        }
      }
      rxBuf = "";
    } else if (rxBuf.length() < 96) {
      rxBuf += c;
    }
  }
#endif
}
