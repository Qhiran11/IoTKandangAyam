// /*
//   ============================================================================
//   DEBUG 02 — PENGUJIAN & KALIBRASI SENSOR ULTRASONIK TANGKI AIR MINUM
//   ============================================================================
//   Cara Pakai: Komentari file .ino lain -> Ctrl+A lalu Ctrl+/ pada tab ini -> Upload.
//   Serial Monitor: 115200 bps.

//   Komponen : JSN-SR04T (Waterproof - disarankan) atau HC-SR04
//   Peta Pin v2.1:
//   - VCC  -> +5V (Buck Converter)
//   - GND  -> Common GND
//   - TRIG -> Pin D25 (GPIO 25) langsung
//   - ECHO -> Pin D26 (GPIO 26) WAJIB lewat Voltage Divider 1kOhm & 2kOhm jika modul 5V!

//   CATATAN KALIBRASI:
//   - JSN-SR04T memiliki blind-spot ~20-25 cm -> pasang minimal 25 cm di atas air penuh!
//   - Catat nilai "Median Jarak" saat tangki KOSONG (0%) dan PENUH (100%),
//     lalu masukkan ke DEFAULT_TANK_EMPTY_CM dan DEFAULT_TANK_FULL_CM di config.h.
//   ============================================================================
// */

// #define PIN_US_TRIG      25    // D25: Output Trigger
// #define PIN_US_ECHO      26    // D26: Input Echo (via Divider 1k/2k jika 5V!)

// // Ubah nilai ini sesuai hasil ukur fisik tangki air minum Anda (dalam cm)
// const float TANK_FULL_CM    = 25.0f; // Sesuaikan jarak air penuh tangkimu
// const float TANK_EMPTY_CM   = 55.0f; // Sesuaikan jarak air kosong tangkimu
// const float MIN_VALID_CM    = 10.0f; // Diubah dari 15.0f ke 10.0f
// const float MAX_VALID_CM    = 200.0f;

// float bacaSatuPingCm(unsigned long& durasiOut) {
//   digitalWrite(PIN_US_TRIG, LOW);
//   delayMicroseconds(5);
//   digitalWrite(PIN_US_TRIG, HIGH);
//   delayMicroseconds(20); // 20 us kompatibel JSN-SR04T & HC-SR04
//   digitalWrite(PIN_US_TRIG, LOW);

//   durasiOut = pulseIn(PIN_US_ECHO, HIGH, 25000UL); // Timeout ~4.2 meter
//   if (durasiOut == 0) return NAN;

//   float jarakCm = (durasiOut * 0.0343f) / 2.0f;
//   if (jarakCm < MIN_VALID_CM || jarakCm > MAX_VALID_CM) return NAN;
//   return jarakCm;
// }

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   pinMode(PIN_US_TRIG, OUTPUT);
//   digitalWrite(PIN_US_TRIG, LOW);
//   pinMode(PIN_US_ECHO, INPUT);

//   Serial.println("============================================================");
//   Serial.println("   DEBUG & KALIBRASI ULTRASONIK TANGKI AIR MINUM (D25/D26)  ");
//   Serial.println("============================================================");
//   Serial.print("Kalibrasi aktif -> PENUH (100%): "); Serial.print(TANK_FULL_CM, 1);
//   Serial.print(" cm | KOSONG (0%): "); Serial.print(TANK_EMPTY_CM, 1); Serial.println(" cm");
//   Serial.println("============================================================");
// }

// void loop() {
//   const int SAMPLES = 7;
//   float vals[SAMPLES];
//   int validCount = 0;

//   Serial.print("7 Sampel (cm): [ ");
//   for (int i = 0; i < SAMPLES; i++) {
//     unsigned long dur = 0;
//     float d = bacaSatuPingCm(dur);
//     if (!isnan(d)) {
//       vals[validCount++] = d;
//       Serial.print(d, 1);
//     } else {
//       Serial.print("ERR");
//     }
//     if (i < SAMPLES - 1) Serial.print(", ");
//     delay(35);
//   }
//   Serial.println(" ]");

//   if (validCount < 3) {
//     Serial.println("STATUS: SENSOR ERROR / TIMEOUT! Cek VCC 5V, GND, TRIG D25, ECHO D26 (Divider 1k/2k).");
//     Serial.println("        (Jika pakai JSN-SR04T, pastikan objek berjarak >= 25 cm!)");
//   } else {
//     // Urutkan untuk ambil Median (tahan lonjakan embun)
//     for (int i = 1; i < validCount; i++) {
//       float key = vals[i];
//       int j = i - 1;
//       while (j >= 0 && vals[j] > key) {
//         vals[j + 1] = vals[j];
//         j--;
//       }
//       vals[j + 1] = key;
//     }
//     float medianCm = vals[validCount / 2];
//     float span = TANK_EMPTY_CM - TANK_FULL_CM;
//     float pct = (span > 1.0f) ? constrain(((TANK_EMPTY_CM - medianCm) / span) * 100.0f, 0.0f, 100.0f) : 0.0f;

//     Serial.print("Median Jarak : "); Serial.print(medianCm, 1); Serial.print(" cm");
//     Serial.print("  |  Level Air : "); Serial.print(pct, 1); Serial.print(" %  -> ");
//     if (pct <= 25.0f)      Serial.println("[RENDAH -> Pompa Air Minum akan ON]");
//     else if (pct >= 85.0f) Serial.println("[PENUH  -> Pompa Air Minum akan OFF]");
//     else                   Serial.println("[NORMAL]");

//     if (medianCm < 10.0f) {
//       Serial.println("PERINGATAN: Jarak < 10 cm (rawan blind-spot jika memakai JSN-SR04T!).");
//     }
//   }
//   Serial.println("------------------------------------------------------------");
//   delay(1500);
// }
