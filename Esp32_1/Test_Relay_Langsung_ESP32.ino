// /*
//   ============================================================================
//   DEBUG 05 — PENGUJIAN MODUL RELAY 4-CH LANGSUNG DARI ESP32 (SINGLE-MCU)
//   ============================================================================
//   Gunakan file ini untuk menguji fisik modul Relay 4-Channel secara langsung
//   dari ESP32 tanpa Arduino (sesuai pin mode USE_ARDUINO_SLAVE = false di config.h).
//   Cara Pakai: Komentari file .ino lain -> Ctrl+A lalu Ctrl+/ pada tab ini -> Upload.
//   Serial Monitor: 115200 bps (Line Ending: Newline).
//
//   Peta Pin Mode Single-ESP32 (Semua Non-Strapping!):
//   - IN1 Relay (R1 Pompa Mist)  -> Pin D23 (GPIO 23)
//   - IN2 Relay (R2 Kipas)       -> Pin D22 (GPIO 22)
//   - IN3 Relay (R3 Pompa Minum) -> Pin D16 (GPIO 16)
//   - IN4 Relay (R4 Lampu)       -> Pin D17 (GPIO 17)
//   - VCC Relay -> +5V Buck Converter | GND -> Common GND
//   ============================================================================
// */
//
// #define RELAY1_PIN 23
// #define RELAY2_PIN 22
// #define RELAY3_PIN 16
// #define RELAY4_PIN 17
//
// // Modul Relay 4-Ch Optocoupler standar bersifat Active LOW (LOW = ON, HIGH = OFF)
// #define RELAY_ON   LOW
// #define RELAY_OFF  HIGH
//
// const int PINS[4] = { RELAY1_PIN, RELAY2_PIN, RELAY3_PIN, RELAY4_PIN };
// const char* NAMES[4] = { "R1 (Mist)", "R2 (Kipas)", "R3 (Air Minum)", "R4 (Lampu)" };
// bool state[4] = { false, false, false, false };
//
// void setRelay(int idx, bool on) {
//   state[idx] = on;
//   digitalWrite(PINS[idx], on ? RELAY_ON : RELAY_OFF);
//   Serial.print("[RELAY] "); Serial.print(NAMES[idx]);
//   Serial.print(" [D"); Serial.print(PINS[idx]); Serial.print("] -> ");
//   Serial.println(on ? "ON (NYALA)" : "OFF (MATI)");
// }
//
// void setup() {
//   Serial.begin(115200);
//   delay(500);
//
//   for (int i = 0; i < 4; i++) {
//     digitalWrite(PINS[i], RELAY_OFF); // Anti-flicker saat boot
//     pinMode(PINS[i], OUTPUT);
//   }
//
//   Serial.println("============================================================");
//   Serial.println("   DEBUG RELAY 4-CH LANGSUNG DARI ESP32 (D23,D22,D16,D17)   ");
//   Serial.println("============================================================");
//   Serial.println("Ketik di Serial Monitor lalu Enter:");
//   Serial.println("  1 / 2 / 3 / 4 : Toggle Relay 1..4");
//   Serial.println("  ALL           : Nyalakan semua relay");
//   Serial.println("  0             : Matikan semua relay");
//   Serial.println("  AUTO          : Uji klik bergantian R1 -> R2 -> R3 -> R4");
//   Serial.println("============================================================");
// }
//
// void loop() {
//   if (!Serial.available()) return;
//   String cmd = Serial.readStringUntil('\n');
//   cmd.trim();
//   cmd.toUpperCase();
//
//   if      (cmd == "1") setRelay(0, !state[0]);
//   else if (cmd == "2") setRelay(1, !state[1]);
//   else if (cmd == "3") setRelay(2, !state[2]);
//   else if (cmd == "4") setRelay(3, !state[3]);
//   else if (cmd == "0") {
//     for (int i = 0; i < 4; i++) setRelay(i, false);
//   }
//   else if (cmd == "ALL") {
//     for (int i = 0; i < 4; i++) setRelay(i, true);
//   }
//   else if (cmd == "AUTO") {
//     for (int i = 0; i < 4; i++) {
//       for (int j = 0; j < 4; j++) setRelay(j, i == j);
//       delay(1200);
//     }
//     for (int j = 0; j < 4; j++) setRelay(j, false);
//   }
// }
