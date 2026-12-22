// /*
//   ============================================================================
//   DEBUG 03 — PENGUJIAN FLOAT SWITCH ANTI-BANJIR & TOMBOL RESET WI-FI
//   ============================================================================
//   Cara Pakai: Komentari file .ino lain -> Ctrl+A lalu Ctrl+/ pada tab ini -> Upload.
//   Serial Monitor: 115200 bps.
//
//   Peta Pin v2.1 (Keduanya memakai INPUT_PULLUP internal ESP32 -> cukup sambung ke GND):
//   - Magnetic Float Switch -> 1 kabel ke Pin D27 (GPIO 27), 1 kabel ke GND
//   - Tombol Reset Wi-Fi    -> 1 kaki ke Pin D14 (GPIO 14), 1 kaki ke GND
//
//   Cara Uji:
//   - Angkat/turunkan pelampung Float Switch -> lihat perubahan NORMAL <-> PENUH (LOW).
//   - Tekan dan tahan Tombol Reset Wi-Fi >= 5 detik -> lihat pemicu RESET WI-FI.
//   ============================================================================
// */
//
// #define PIN_FLOAT_FULL     27   // D27: LOW saat sakelar pelampung aktif (TANGKI PENUH)
// #define PIN_BTN_WIFI_RESET 14   // D14: LOW saat tombol ditekan
//
// unsigned long btnStartMs = 0;
// unsigned long lastPrintMs = 0;
//
// void setup() {
//   Serial.begin(115200);
//   delay(500);
//
//   pinMode(PIN_FLOAT_FULL, INPUT_PULLUP);
//   pinMode(PIN_BTN_WIFI_RESET, INPUT_PULLUP);
//
//   Serial.println("============================================================");
//   Serial.println("   DEBUG FLOAT SWITCH (D27) & TOMBOL RESET WI-FI (D14)      ");
//   Serial.println("============================================================");
//   Serial.println("Sambungkan sakelar/tombol antara Pin GPIO dan GND.");
// }
//
// void loop() {
//   bool floatActive = (digitalRead(PIN_FLOAT_FULL) == LOW);
//   bool btnPressed  = (digitalRead(PIN_BTN_WIFI_RESET) == LOW);
//   unsigned long now = millis();
//
//   unsigned long holdMs = 0;
//   if (btnPressed) {
//     if (btnStartMs == 0) btnStartMs = now;
//     holdMs = now - btnStartMs;
//   } else {
//     btnStartMs = 0;
//   }
//
//   if (now - lastPrintMs >= 1000UL) {
//     lastPrintMs = now;
//     Serial.print("Float Switch [D27]: ");
//     Serial.print(floatActive ? "LOW  [PENUH / CUTOFF POMPA!]" : "HIGH [NORMAL / BELUM PENUH]");
//     Serial.print("  |  Tombol Reset [D14]: ");
//     if (btnPressed) {
//       Serial.print("DITEKAN (");
//       Serial.print(holdMs / 1000.0f, 1);
//       Serial.print(" dtk)");
//       if (holdMs >= 5000UL) Serial.print(" >>> RESET WI-FI TERPICU! <<<");
//       Serial.println();
//     } else {
//       Serial.println("DILEPAS");
//     }
//   }
// }
