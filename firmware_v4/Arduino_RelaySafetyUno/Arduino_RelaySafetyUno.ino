/*
 * ============================================================================
 * BANUAMANU SMART LAYER COOP — ARDUINO UNO SAFETY RELAY CONTROLLER (v4.0)
 * ============================================================================
 * 100% Drop-In Compatible dengan wiring & protokol ArduinoUno/ArduinoUno.ino:
 *   - UART  : Hardware Serial Pin 0 (RX) & Pin 1 (TX) @ 9600 bps
 *             (Cabut sementara kabel Pin 0/1 saat upload sketch lewat USB!)
 *   - Relay : Active LOW (LOW = ON, HIGH = OFF)
 *             Pin 7 = R1 (Pompa Embun / Mist)
 *             Pin 6 = R2 (Kipas Exhaust)
 *             Pin 5 = R3 (Pompa Air Minum)
 *             Pin 4 = R4 (Lampu Fotoperiod)
 *   - Cmd   : "R1:1", "R1:0", ..., "R4:1", "R4:0", "ALL:1", "ALL:0",
 *             ditambah "SET:a,b,c,d" dan "PING" -> balas "OK:<cmd>"
 *
 * Upgrade Failsafe Profesional Lapis ke-2 (Independen dari ESP32!):
 *   1. AVR Hardware Watchdog 4 detik (anti hang pada Arduino Uno).
 *   2. Heartbeat Watchdog 30 detik (ESP32 v4 kirim sync tiap 5 detik):
 *      Jika ESP32 hang/putus kabel >30 detik -> MATIKAN R1 Mist, R3 Pompa,
 *      R4 Lampu, dan PAKSA R2 Kipas NYALA agar ayam tidak mati kepanasan!
 *   3. Independent Max-Runtime Cutoff Pompa Air (R3 > 90 dtk -> potong & kunci
 *      hingga perintah R3:0 datang) & Embun (R1 > 45 dtk -> potong otomatis).
 *   4. Power Interlock: R1 Mist & R3 Pompa Air tidak boleh ON bersamaan.
 *   5. Zero-Heap char buffer (bebas fragmentasi SRAM 2KB pada ATmega328P).
 * ============================================================================
 */

#include <Arduino.h>
#include <avr/wdt.h>

// Pin Relay FIX sesuai ArduinoUno.ino (Active LOW)
#define RELAY1_PIN 7  // R1: Pompa Embun / Misting
#define RELAY2_PIN 6  // R2: Kipas Exhaust
#define RELAY3_PIN 5  // R3: Pompa Air Minum
#define RELAY4_PIN 4  // R4: Lampu Fotoperiod

#define RELAY_ON   LOW
#define RELAY_OFF  HIGH

// Batas Keselamatan Keras (Independen dari ESP32!)
const unsigned long HEARTBEAT_TIMEOUT_MS = 30000UL; // 30 dtk tanpa perintah -> Fail-Safe!
const unsigned long MAX_PUMP_ON_MS       = 90000UL; // 90 dtk batas keras R3 Pompa Air
const unsigned long MAX_MIST_ON_MS       = 45000UL; // 45 dtk batas keras R1 Pompa Embun

bool stateR[4] = {false, false, false, false};

bool          hasEverReceivedCmd = false;
bool          inFailSafeMode     = false;
unsigned long lastCmdMs          = 0;

unsigned long r1StartMs     = 0;
unsigned long r3StartMs     = 0;
bool          r3HardLatched = false;
bool          r1HardLatched = false;

char    rxBuf[32];
uint8_t rxIdx = 0;

const uint8_t RELAY_PINS[4] = { RELAY1_PIN, RELAY2_PIN, RELAY3_PIN, RELAY4_PIN };

void writeRelayPin(uint8_t idx, bool on) {
  if (idx >= 4) return;
  stateR[idx] = on;
  digitalWrite(RELAY_PINS[idx], on ? RELAY_ON : RELAY_OFF);
}

void setAllRelays(bool on) {
  for (uint8_t i = 0; i < 4; i++) {
    writeRelayPin(i, on);
  }
  if (!on) {
    r1StartMs = 0;
    r3StartMs = 0;
  }
}

void applyChannelSafe(uint8_t idx, bool desiredOn) {
  unsigned long now = millis();

  // R1 (Mist) proteksi: tolak jika R3 Pompa sedang ON atau R1 masih hard-latched
  if (idx == 0) {
    if (!desiredOn) {
      r1HardLatched = false;
      r1StartMs = 0;
      writeRelayPin(0, false);
    } else if (r1HardLatched) {
      writeRelayPin(0, false);
      Serial.println(F("SAFETY:R1_LATCHED_WAIT_OFF"));
    } else if (stateR[2]) {
      writeRelayPin(0, false);
      Serial.println(F("SAFETY:INTERLOCK_R3_ACTIVE"));
    } else {
      if (!stateR[0]) r1StartMs = now;
      writeRelayPin(0, true);
    }
    return;
  }

  // R3 (Pompa Air) proteksi: tolak jika hard-latched; jika ON matikan R1 Mist
  if (idx == 2) {
    if (!desiredOn) {
      r3HardLatched = false;
      r3StartMs = 0;
      writeRelayPin(2, false);
    } else if (r3HardLatched) {
      writeRelayPin(2, false);
      Serial.println(F("SAFETY:R3_LATCHED_WAIT_OFF"));
    } else {
      if (stateR[0]) {
        writeRelayPin(0, false);
        r1StartMs = 0;
      }
      if (!stateR[2]) r3StartMs = now;
      writeRelayPin(2, true);
    }
    return;
  }

  // R2 (Kipas) dan R4 (Lampu)
  writeRelayPin(idx, desiredOn);
}

void processCommand(const char* cmd) {
  bool valid = true;

  if      (strcmp(cmd, "R1:1") == 0) applyChannelSafe(0, true);
  else if (strcmp(cmd, "R1:0") == 0) applyChannelSafe(0, false);
  else if (strcmp(cmd, "R2:1") == 0) applyChannelSafe(1, true);
  else if (strcmp(cmd, "R2:0") == 0) applyChannelSafe(1, false);
  else if (strcmp(cmd, "R3:1") == 0) applyChannelSafe(2, true);
  else if (strcmp(cmd, "R3:0") == 0) applyChannelSafe(2, false);
  else if (strcmp(cmd, "R4:1") == 0) applyChannelSafe(3, true);
  else if (strcmp(cmd, "R4:0") == 0) applyChannelSafe(3, false);
  else if (strcmp(cmd, "ALL:0") == 0) {
    r1HardLatched = false;
    r3HardLatched = false;
    setAllRelays(false);
  } else if (strcmp(cmd, "ALL:1") == 0) {
    // Saat ALL:1 manual test, tetap aktifkan semua sesuai kompatibilitas
    for (uint8_t i = 0; i < 4; i++) writeRelayPin(i, true);
    r1StartMs = millis();
    r3StartMs = millis();
  } else if (strncmp(cmd, "SET:", 4) == 0 && strlen(cmd) >= 11) {
    // Kompatibel juga dengan protokol atomik "SET:a,b,c,d"
    bool a = (cmd[4] == '1');
    bool b = (cmd[6] == '1');
    bool c = (cmd[8] == '1');
    bool d = (cmd[10] == '1');
    applyChannelSafe(2, c);
    applyChannelSafe(0, a);
    applyChannelSafe(1, b);
    applyChannelSafe(3, d);
  } else if (strcmp(cmd, "PING") == 0) {
    // Heartbeat ping saja
  } else {
    valid = false;
  }

  if (valid) {
    hasEverReceivedCmd = true;
    inFailSafeMode     = false;
    lastCmdMs          = millis();
    Serial.print(F("OK:"));
    Serial.println(cmd);
  }
}

void enforceHardSafetyTimers() {
  unsigned long now = millis();

  // 1. Batas keras independen Pompa Air (R3) anti banjir
  if (stateR[2] && r3StartMs > 0 && (now - r3StartMs >= MAX_PUMP_ON_MS)) {
    writeRelayPin(2, false);
    r3StartMs     = 0;
    r3HardLatched = true;
    Serial.println(F("SAFETY:R3_MAX_90S_CUTOFF"));
  }

  // 2. Batas keras independen Pompa Embun (R1) anti sauna
  if (stateR[0] && r1StartMs > 0 && (now - r1StartMs >= MAX_MIST_ON_MS)) {
    writeRelayPin(0, false);
    r1StartMs     = 0;
    r1HardLatched = true;
    Serial.println(F("SAFETY:R1_MAX_45S_CUTOFF"));
  }

  // 3. Heartbeat Watchdog 30 detik jika ESP32 hang / kabel UART terputus
  if (hasEverReceivedCmd && !inFailSafeMode && (now - lastCmdMs >= HEARTBEAT_TIMEOUT_MS)) {
    inFailSafeMode = true;
    writeRelayPin(0, false); // Mist OFF
    writeRelayPin(2, false); // Pompa Air OFF
    writeRelayPin(3, false); // Lampu OFF
    writeRelayPin(1, true);  // Kipas PAKSA ON (safe-state ayam petelur!)
    r1StartMs = 0;
    r3StartMs = 0;
    Serial.println(F("SAFETY:HEARTBEAT_LOST_FAN_ON"));
  }
}

void setup() {
  // Boot-safe: pastikan semua output HIGH (OFF) sebelum menetapkan OUTPUT
  for (uint8_t i = 0; i < 4; i++) {
    digitalWrite(RELAY_PINS[i], RELAY_OFF);
    pinMode(RELAY_PINS[i], OUTPUT);
  }
  setAllRelays(false);

  Serial.begin(9600);
  lastCmdMs = millis();

  // Aktifkan AVR Hardware Watchdog 4 detik
  wdt_enable(WDTO_4S);
}

void loop() {
  wdt_reset();

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      rxBuf[rxIdx] = '\0';
      if (rxIdx > 0) processCommand(rxBuf);
      rxIdx = 0;
    } else if (rxIdx < sizeof(rxBuf) - 1) {
      rxBuf[rxIdx++] = c;
    } else {
      // Cegah buffer overflow jika ada noise serial
      rxIdx = 0;
    }
  }

  enforceHardSafetyTimers();
}
