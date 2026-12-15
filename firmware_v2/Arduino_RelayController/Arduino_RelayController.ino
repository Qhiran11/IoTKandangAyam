/*
 * ============================================================================
 * BANUAMANU SMART LAYER COOP — ARDUINO RELAY SAFETY CONTROLLER (v2.0)
 * ============================================================================
 * Mendukung 2 pilihan board (pilih salah satu di bawah):
 *   1. BOARD_ARDUINO_MEGA : UART lewat Serial1 (Pin 18 TX1, Pin 19 RX1)
 *                           Relay di Pin 22, 23, 24, 25 (Sesuai Skema KiCad!)
 *   2. BOARD_ARDUINO_UNO  : UART lewat SoftwareSerial (Pin 10 RX, Pin 11 TX)
 *                           Relay di Pin 7, 6, 5, 4 (USB Pin 0/1 tetap bebas!)
 *
 * Fitur Keamanan Profesional (Safety Fail-Safe):
 *   1. AVR Hardware Watchdog Timer (4 detik) — auto-reset jika Arduino hang.
 *   2. Heartbeat Timeout (30 detik) — jika ESP32 mati/hang/kabel UART putus:
 *      - R1 (Pompa Mist)  -> PAKSA MATI (cegah banjir & ayam basah kuyup)
 *      - R3 (Pompa Minum) -> PAKSA MATI (cegah banjir & pompa terbakar)
 *      - R2 (Kipas)       -> PAKSA NYALA (cegah ayam mati kepanasan!)
 *      - R4 (Lampu)       -> PAKSA MATI
 *   3. Independent Hardware Runtime Cutoff:
 *      - R1 (Mist) tidak pernah boleh menyala terus > 35 detik!
 *      - R3 (Pompa Minum) tidak pernah boleh menyala terus > 75 detik!
 *
 * Protokol UART (9600 bps, diakhiri '\n'):
 *   - SET:<r1>,<r2>,<r3>,<r4>   -> Contoh: SET:0,1,0,1  (Atomic update 4 relay)
 *   - PING                      -> Balas PONG:<r1>,<r2>,<r3>,<r4>,<failsafe>
 *   - STATUS                    -> Balas STATUS:<r1>,<r2>,<r3>,<r4>,<failsafe>
 *   - Kompatibel perintah lama  -> R1:1, R1:0, ..., R4:1, R4:0, ALL:1, ALL:0
 * ============================================================================
 */

#include <Arduino.h>
#include <avr/wdt.h>

// ============================================================================
// PILIH BOARD ARDUINO ANDA (AKTIFKAN SALAH SATU SAJA!)
// Catatan: Dapat juga di-override lewat compiler flag (-DBOARD_ARDUINO_MEGA)
//          seperti pada GitHub Actions CI.
// ============================================================================
#if !defined(BOARD_ARDUINO_MEGA) && !defined(BOARD_ARDUINO_UNO)
  // #define BOARD_ARDUINO_MEGA   // Aktifkan ini jika memakai Arduino Mega 2560 (sesuai KiCad)
  #define BOARD_ARDUINO_UNO       // Default: aktifkan ini jika memakai Arduino Uno
#endif

#if defined(BOARD_ARDUINO_MEGA)
  #define RELAY1_PIN 22  // R1: Pompa Embun / Mist 12V DC
  #define RELAY2_PIN 23  // R2: Kipas Exhaust
  #define RELAY3_PIN 24  // R3: Pompa Isi Air Minum 12V DC
  #define RELAY4_PIN 25  // R4: Lampu Fotoperiod
  #define UART_ESP   Serial1  // Pin 19 (RX1) <- ESP32 D17 | Pin 18 (TX1) -> Voltage Divider -> ESP32 D16
#elif defined(BOARD_ARDUINO_UNO)
  #include <SoftwareSerial.h>
  #define RELAY1_PIN 7   // R1: Pompa Embun / Mist 12V DC
  #define RELAY2_PIN 6   // R2: Kipas Exhaust
  #define RELAY3_PIN 5   // R3: Pompa Isi Air Minum 12V DC
  #define RELAY4_PIN 4   // R4: Lampu Fotoperiod
  #define UNO_SW_RX  10  // Pin 10 <- ESP32 D17 (TX2)
  #define UNO_SW_TX  11  // Pin 11 -> Voltage Divider 1k/2k -> ESP32 D16 (RX2)
  SoftwareSerial swSerial(UNO_SW_RX, UNO_SW_TX);
  #define UART_ESP   swSerial
#else
  #error "Pilih BOARD_ARDUINO_MEGA atau BOARD_ARDUINO_UNO!"
#endif

// Modul Relay 4-Channel Optocoupler standar bersifat Active LOW
#define RELAY_ON   LOW
#define RELAY_OFF  HIGH

// Parameter Keselamatan Independen (Lapisan Proteksi Kedua di luar ESP32)
const unsigned long HEARTBEAT_TIMEOUT_MS = 30000UL; // 30 detik tanpa kabar ESP32 -> Fail-Safe!
const unsigned long MAX_MIST_CONT_MS     = 35000UL; // Maksimal Pompa Mist nyala nonstop (35 dtk)
const unsigned long MAX_WATER_CONT_MS    = 75000UL; // Maksimal Pompa Air Minum nyala nonstop (75 dtk)
const unsigned long PUMP_COOLDOWN_MS     = 10000UL; // Jeda paksa setelah cutoff darurat

bool relayState[4] = {false, false, false, false};
unsigned long relayOnSinceMs[4] = {0, 0, 0, 0};
bool pumpCutoffLatched[4] = {false, false, false, false};
unsigned long pumpUnlockAtMs[4] = {0, 0, 0, 0};
unsigned long lastEspMsgMs = 0;
bool failsafeActive = false;

String rxBuffer = "";

// ============================================================================
// FUNGSI BANTU RELAY
// ============================================================================
const uint8_t RELAY_PINS[4] = {RELAY1_PIN, RELAY2_PIN, RELAY3_PIN, RELAY4_PIN};

void writeRelayChannel(uint8_t idx, bool turnOn) {
  if (idx >= 4) return;

  // Jika channel terkunci oleh safety cutoff, tolak perintah ON sampai ESP32 kirim OFF & cooldown selesai
  if (pumpCutoffLatched[idx]) {
    if (!turnOn && (long)(millis() - pumpUnlockAtMs[idx]) >= 0) {
      pumpCutoffLatched[idx] = false;
      Serial.print("[SAFETY] Lockout dilepas untuk Relay ");
      Serial.println(idx + 1);
    } else if (turnOn) {
      digitalWrite(RELAY_PINS[idx], RELAY_OFF);
      relayState[idx] = false;
      return;
    }
  }

  if (turnOn && !relayState[idx]) {
    relayOnSinceMs[idx] = millis();
  } else if (!turnOn) {
    relayOnSinceMs[idx] = 0;
  }
  relayState[idx] = turnOn;
  digitalWrite(RELAY_PINS[idx], turnOn ? RELAY_ON : RELAY_OFF);
}

void enterFailSafe() {
  if (!failsafeActive) {
    failsafeActive = true;
    Serial.println("[SAFETY] HEARTBEAT ESP32 HILANG >30 dtk! Masuk mode FAIL-SAFE!");
    UART_ESP.println("SAFETY:FAILSAFE_ENGAGED");
  }
  // Matikan seluruh pompa air/embun & lampu; nyalakan kipas demi keselamatan ayam
  writeRelayChannel(0, false); // R1 Mist OFF
  writeRelayChannel(1, true);  // R2 Kipas ON (anti heat-stroke!)
  writeRelayChannel(2, false); // R3 Pompa Minum OFF
  writeRelayChannel(3, false); // R4 Lampu OFF
}

void sendStateReply(const char* prefix) {
  char msg[40];
  snprintf(msg, sizeof(msg), "%s:%d,%d,%d,%d,%d",
           prefix,
           relayState[0] ? 1 : 0,
           relayState[1] ? 1 : 0,
           relayState[2] ? 1 : 0,
           relayState[3] ? 1 : 0,
           failsafeActive ? 1 : 0);
  UART_ESP.println(msg);
}

void enforceIndependentPumpLimits() {
  unsigned long now = millis();

  // Proteksi Lapis-2 untuk Pompa Mist (R1) — terkunci sampai ESP32 kirim OFF + cooldown
  if (relayState[0] && relayOnSinceMs[0] > 0 && (now - relayOnSinceMs[0] >= MAX_MIST_CONT_MS)) {
    writeRelayChannel(0, false);
    pumpCutoffLatched[0] = true;
    pumpUnlockAtMs[0] = now + PUMP_COOLDOWN_MS;
    Serial.println("[SAFETY] R1 Mist diputus paksa (>35 dtk nonstop) & di-latch!");
    UART_ESP.println("SAFETY:R1_MAX_RUNTIME_CUTOFF");
  }

  // Proteksi Lapis-2 untuk Pompa Air Minum (R3) — terkunci sampai ESP32 kirim OFF + cooldown
  if (relayState[2] && relayOnSinceMs[2] > 0 && (now - relayOnSinceMs[2] >= MAX_WATER_CONT_MS)) {
    writeRelayChannel(2, false);
    pumpCutoffLatched[2] = true;
    pumpUnlockAtMs[2] = now + PUMP_COOLDOWN_MS;
    Serial.println("[SAFETY] R3 Pompa Air Minum diputus paksa (>75 dtk nonstop) & di-latch!");
    UART_ESP.println("SAFETY:R3_MAX_RUNTIME_CUTOFF");
  }
}

void processCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;

  lastEspMsgMs = millis();
  if (failsafeActive) {
    failsafeActive = false;
    Serial.println("[INFO] Komunikasi ESP32 pulih — keluar dari mode Fail-Safe.");
  }

  // 1. Protokol Atomic v2.0: SET:a,b,c,d
  if (cmd.startsWith("SET:")) {
    int a = 0, b = 0, c = 0, d = 0;
    if (sscanf(cmd.c_str() + 4, "%d,%d,%d,%d", &a, &b, &c, &d) == 4) {
      writeRelayChannel(0, a != 0);
      writeRelayChannel(1, b != 0);
      writeRelayChannel(2, c != 0);
      writeRelayChannel(3, d != 0);
      sendStateReply("ACK");
      return;
    } else {
      UART_ESP.println("ERR:BAD_SET_FORMAT");
      return;
    }
  }

  // 2. Heartbeat & Query
  if (cmd == "PING") {
    sendStateReply("PONG");
    return;
  }
  if (cmd == "STATUS") {
    sendStateReply("STATUS");
    return;
  }

  // 3. Kompatibilitas Perintah Tunggal v1.0 (untuk pengujian manual)
  if      (cmd == "R1:1") writeRelayChannel(0, true);
  else if (cmd == "R1:0") writeRelayChannel(0, false);
  else if (cmd == "R2:1") writeRelayChannel(1, true);
  else if (cmd == "R2:0") writeRelayChannel(1, false);
  else if (cmd == "R3:1") writeRelayChannel(2, true);
  else if (cmd == "R3:0") writeRelayChannel(2, false);
  else if (cmd == "R4:1") writeRelayChannel(3, true);
  else if (cmd == "R4:0") writeRelayChannel(3, false);
  else if (cmd == "ALL:1") {
    for (uint8_t i = 0; i < 4; i++) writeRelayChannel(i, true);
  } else if (cmd == "ALL:0") {
    for (uint8_t i = 0; i < 4; i++) writeRelayChannel(i, false);
  } else {
    UART_ESP.println("ERR:UNKNOWN_CMD");
    return;
  }

  UART_ESP.println("OK:" + cmd);
}

// ============================================================================
// SETUP & LOOP
// ============================================================================
void setup() {
  // Matikan WDT terlebih dahulu saat boot agar aman pada bootloader lama
  wdt_disable();

  // Inisialisasi semua pin relay ke OFF SEBELUM pinMode OUTPUT (anti-flicker saat boot!)
  for (uint8_t i = 0; i < 4; i++) {
    digitalWrite(RELAY_PINS[i], RELAY_OFF);
    pinMode(RELAY_PINS[i], OUTPUT);
    relayState[i] = false;
    relayOnSinceMs[i] = 0;
  }

  Serial.begin(115200);   // USB Debug Monitor
  UART_ESP.begin(9600);   // Jalur komunikasi ke ESP32

  lastEspMsgMs = millis();

  Serial.println("====================================================");
  Serial.println(" BANUAMANU ARDUINO RELAY SAFETY CONTROLLER v2.0");
#if defined(BOARD_ARDUINO_MEGA)
  Serial.println(" Board: ARDUINO MEGA 2560 (Serial1 Pin 18/19)");
#else
  Serial.println(" Board: ARDUINO UNO (SoftwareSerial Pin 10/11)");
#endif
  Serial.println("====================================================");

  // Aktifkan Hardware Watchdog 4 detik
  wdt_enable(WDTO_4S);
}

void loop() {
  wdt_reset();

  // 1. Terima data dari ESP32
  while (UART_ESP.available() > 0) {
    char c = (char)UART_ESP.read();
    if (c == '\n') {
      processCommand(rxBuffer);
      rxBuffer = "";
    } else if (c != '\r' && rxBuffer.length() < 48) {
      rxBuffer += c;
    }
  }

  // 2. Pengujian manual via USB Serial Monitor (opsional)
  while (Serial.available() > 0) {
    static String dbgBuf = "";
    char c = (char)Serial.read();
    if (c == '\n') {
      processCommand(dbgBuf);
      dbgBuf = "";
    } else if (c != '\r' && dbgBuf.length() < 48) {
      dbgBuf += c;
    }
  }

  // 3. Cek Heartbeat ESP32 (jika ESP32 hang/mati > 30 detik -> Fail-Safe!)
  if (millis() - lastEspMsgMs >= HEARTBEAT_TIMEOUT_MS) {
    enterFailSafe();
  }

  // 4. Cek batas durasi pompa independen
  enforceIndependentPumpLimits();
}
