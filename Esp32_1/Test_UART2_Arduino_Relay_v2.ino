// /*
//   ============================================================================
//   DEBUG 04 — PENGUJIAN INTERAKTIF UART2 KE ARDUINO RELAY CONTROLLER (v2.0)
//   ============================================================================
//   Cara Pakai: Komentari file .ino lain -> Ctrl+A lalu Ctrl+/ pada tab ini -> Upload.
//   Serial Monitor: 115200 bps (Line Ending: Newline).
//
//   Peta Pin Standar ESP32 DevKit v2.1:
//   - ESP32 D17 (TX2) -> Langsung ke RX Arduino (Mega Pin 19 RX1 / Uno Pin 10 SW_RX)
//   - ESP32 D16 (RX2) <- Lewat Voltage Divider 1k & 2k <- TX Arduino (Mega Pin 18 / Uno Pin 11)
//   - GND ESP32       -> WAJIB satu Common Ground dengan GND Arduino!
//
//   Perintah Interaktif di Serial Monitor (ketik lalu tekan Enter):
//   - 1 / 2 / 3 / 4 : Toggle ON/OFF Relay 1 (Mist) / 2 (Kipas) / 3 (Air) / 4 (Lampu)
//   - 0             : Matikan semua relay (SET:0,0,0,0)
//   - P             : Kirim PING (cek respon PONG + waktu latensi)
//   - S             : Kirim STATUS (cek status relay & failsafe di Arduino)
//   - AUTO          : Jalankan siklus uji otomatis R1 -> R2 -> R3 -> R4 -> OFF
//   ============================================================================
// */
//
// #define PIN_UART_RX2   16   // D16 (RX2) <- Dari TX Arduino (lewat Divider 1k/2k)
// #define PIN_UART_TX2   17   // D17 (TX2) -> Ke RX Arduino (langsung)
// #define UART_BAUDRATE  9600
//
// bool rState[4] = { false, false, false, false };
// unsigned long lastPingMs = 0;
//
// void kirimDanTungguBalasan(const String& cmd) {
//   while (Serial2.available()) Serial2.read(); // Bersihkan buffer lama
//
//   unsigned long t0 = millis();
//   Serial2.println(cmd);
//   Serial.print("[ESP32 -> ARD] ");
//   Serial.print(cmd);
//
//   String balasan = "";
//   while (millis() - t0 < 500UL) {
//     if (Serial2.available()) {
//       balasan = Serial2.readStringUntil('\n');
//       balasan.trim();
//       break;
//     }
//   }
//
//   if (balasan.length() > 0) {
//     Serial.print("   |   [ARD -> ESP32] ");
//     Serial.print(balasan);
//     Serial.print(" (");
//     Serial.print(millis() - t0);
//     Serial.println(" ms) [OK]");
//   } else {
//     Serial.println("   |   [NO_ACK! Cek kabel RX/TX, GND, Divider 1k/2k & baud 9600]");
//   }
// }
//
// void kirimStateRelay() {
//   char buf[24];
//   snprintf(buf, sizeof(buf), "SET:%d,%d,%d,%d",
//            rState[0] ? 1 : 0, rState[1] ? 1 : 0,
//            rState[2] ? 1 : 0, rState[3] ? 1 : 0);
//   kirimDanTungguBalasan(String(buf));
// }
//
// void tampilkanMenu() {
//   Serial.println("============================================================");
//   Serial.println("   DEBUG INTERAKTIF UART2 -> ARDUINO RELAY CONTROLLER v2.0  ");
//   Serial.println("============================================================");
//   Serial.printf("UART2: RX=D%d, TX=D%d (%d bps)\n", PIN_UART_RX2, PIN_UART_TX2, UART_BAUDRATE);
//   Serial.println("Ketik perintah lalu Enter:");
//   Serial.println("  1 = Toggle R1 (Pompa Mist)    |  2 = Toggle R2 (Kipas)");
//   Serial.println("  3 = Toggle R3 (Pompa Minum)   |  4 = Toggle R4 (Lampu)");
//   Serial.println("  0 = Matikan Semua Relay       |  P = PING | S = STATUS");
//   Serial.println("  AUTO = Uji berurutan R1 -> R2 -> R3 -> R4 -> Semua OFF");
//   Serial.println("============================================================");
// }
//
// void setup() {
//   Serial.begin(115200);
//   delay(500);
//   Serial2.begin(UART_BAUDRATE, SERIAL_8N1, PIN_UART_RX2, PIN_UART_TX2);
//   tampilkanMenu();
//   kirimDanTungguBalasan("PING");
// }
//
// void loop() {
//   // Heartbeat PING otomatis tiap 5 detik agar Arduino tidak masuk Fail-Safe 30 dtk
//   if (millis() - lastPingMs >= 5000UL) {
//     lastPingMs = millis();
//     kirimDanTungguBalasan("PING");
//   }
//
//   if (Serial.available()) {
//     String in = Serial.readStringUntil('\n');
//     in.trim();
//     in.toUpperCase();
//
//     if (in == "1")      { rState[0] = !rState[0]; kirimStateRelay(); }
//     else if (in == "2") { rState[1] = !rState[1]; kirimStateRelay(); }
//     else if (in == "3") { rState[2] = !rState[2]; kirimStateRelay(); }
//     else if (in == "4") { rState[3] = !rState[3]; kirimStateRelay(); }
//     else if (in == "0") {
//       for (int i = 0; i < 4; i++) rState[i] = false;
//       kirimStateRelay();
//     }
//     else if (in == "P") { kirimDanTungguBalasan("PING"); }
//     else if (in == "S") { kirimDanTungguBalasan("STATUS"); }
//     else if (in == "AUTO") {
//       Serial.println(">>> Mulai Uji Siklus Otomatis R1..R4 <<<");
//       for (int i = 0; i < 4; i++) {
//         for (int j = 0; j < 4; j++) rState[j] = (i == j);
//         kirimStateRelay();
//         delay(1500);
//       }
//       for (int j = 0; j < 4; j++) rState[j] = false;
//       kirimStateRelay();
//       Serial.println(">>> Uji Siklus Selesai <<<");
//     }
//     else if (in.length() > 0) {
//       tampilkanMenu();
//     }
//   }
// }
