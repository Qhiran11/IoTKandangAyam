// /*
//   ============================================================================
//   DEBUG 01 — PENGUJIAN 4x SENSOR SUHU & KELEMBAPAN DHT11 / DHT22 (V182)
//   ============================================================================
//   Cara Pakai di Arduino IDE:
//   1. Pastikan file .ino lain di folder Esp32_1 dalam keadaan dikomentari (//).
//   2. Tekan Ctrl+A lalu Ctrl+/ pada tab ini untuk mengaktifkan kode.
//   3. Upload ke ESP32 Dev Module -> Buka Serial Monitor (115200 bps).

//   Peta Pin v2.1 (VCC +3.3V, GND Common, Kabel disarankan <= 1.5 - 2 meter):
//   - DHT #1 (Zona 1 - Kiri / Inlet)   -> Pin D33 (GPIO 33)
//   - DHT #2 (Zona 2 - Tengah / Ayam)  -> Pin D18 (GPIO 18)
//   - DHT #3 (Zona 3 - Kanan / Exhaust)-> Pin D19 (GPIO 19)
//   - DHT #4 (Zona 4 - Atas / Luar)    -> Pin D21 (GPIO 21)

//   CATATAN PENTING MODUL PCB V182 (Cangkang Biru):
//   - Urutan pin PCB hitam V182: [+] = 3.3V (pinggir), [out] = DATA (TENGAH), [-] = GND.
//   - Jika pembacaan suhu ~1.5 - 2.5 C & RH ~7 - 28%, ubah DHTx_TYPE ke DHT22!
//   ============================================================================
// */

// #include "DHT.h"

// // Pin 4 Sensor DHT (Sesuai Peta Pin Final v2.1)
// #define PIN_DHT_1   33   // Zona 1: Kiri / Inlet
// #define PIN_DHT_2   18   // Zona 2: Tengah / Area Ayam
// #define PIN_DHT_3   19   // Zona 3: Kanan / Exhaust
// #define PIN_DHT_4   21   // Zona 4: Atas / Pembanding Luar

// // Tipe per-sensor: ubah ke DHT22 jika modul PCB V182 terbaca ~1.5 - 2.5 C!
// #define DHT1_TYPE   DHT22
// #define DHT2_TYPE   DHT22
// #define DHT3_TYPE   DHT22
// #define DHT4_TYPE   DHT22

// DHT dht1(PIN_DHT_1, DHT1_TYPE);
// DHT dht2(PIN_DHT_2, DHT2_TYPE);
// DHT dht3(PIN_DHT_3, DHT3_TYPE);
// DHT dht4(PIN_DHT_4, DHT4_TYPE);

// DHT* dhtList[4] = { &dht1, &dht2, &dht3, &dht4 };
// const int DHT_PINS[4] = { PIN_DHT_1, PIN_DHT_2, PIN_DHT_3, PIN_DHT_4 };
// const char* DHT_LABELS[4] = {
//   "DHT #1 (Kiri/Inlet)  ",
//   "DHT #2 (Tengah/Ayam) ",
//   "DHT #3 (Kanan/Exh)   ",
//   "DHT #4 (Atas/Luar)   "
// };

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   for (int i = 0; i < 4; i++) {
//     pinMode(DHT_PINS[i], INPUT_PULLUP);
//     dhtList[i]->begin();
//   }

//   Serial.println("============================================================");
//   Serial.println("     DEBUG 4x SENSOR SUHU & KELEMBAPAN (DHT11 / DHT22)      ");
//   Serial.println("============================================================");
//   Serial.println("Pin aktif: D33 (#1), D18 (#2), D19 (#3), D21 (#4) | VCC 3.3V");
//   Serial.println("Menunggu stabilisasi awal sensor (2 detik)...");
//   delay(2000);
// }

// void loop() {
//   float tSum = 0.0f, hSum = 0.0f;
//   float tMin = 999.0f, tMax = -999.0f;
//   int okCount = 0;

//   Serial.println("\n------------------------------------------------------------");
//   for (int i = 0; i < 4; i++) {
//     float t = dhtList[i]->readTemperature();
//     float h = dhtList[i]->readHumidity();

//     Serial.print(DHT_LABELS[i]);
//     Serial.print("[D");
//     Serial.print(DHT_PINS[i]);
//     Serial.print("] -> ");

//     if (isnan(t) || isnan(h)) {
//       Serial.println("ERROR / TIDAK TERDETEKSI (Cek kabel & urutan pin +/out/-)");
//     } else {
//       Serial.print("Suhu: ");
//       Serial.print(t, 1);
//       Serial.print(" C | Lembap: ");
//       Serial.print(h, 1);
//       Serial.print(" %");

//       // Deteksi otomatis anomali protokol V182 (DHT22 terbaca sebagai DHT11)
//       if (t < 8.0f) {
//         Serial.print("  [PERINGATAN: Suhu <8C! Ubah DHT");
//         Serial.print(i + 1);
//         Serial.print("_TYPE ke DHT22!]");
//       }
//       Serial.println();

//       tSum += t;
//       hSum += h;
//       if (t < tMin) tMin = t;
//       if (t > tMax) tMax = t;
//       okCount++;
//     }
//   }

//   Serial.println("------------------------------------------------------------");
//   if (okCount > 0) {
//     float avgT = tSum / okCount;
//     float avgH = hSum / okCount;
//     float dT   = (okCount > 1) ? (tMax - tMin) : 0.0f;
//     float thi  = (1.8f * avgT + 32.0f) - (0.55f - 0.0055f * avgH) * (1.8f * avgT - 26.0f);

//     Serial.print("Sensor Aktif : "); Serial.print(okCount); Serial.println(" / 4");
//     Serial.print("Rata-Rata    : "); Serial.print(avgT, 1); Serial.print(" C | RH: ");
//     Serial.print(avgH, 1); Serial.print(" % | Delta Suhu: "); Serial.print(dT, 1); Serial.println(" C");
//     Serial.print("Indeks THI   : "); Serial.print(thi, 1);
//     if (thi >= 76.0f)      Serial.println("  [HEAT STRESS]");
//     else if (thi >= 72.0f) Serial.println("  [WASPADA]");
//     else                   Serial.println("  [NYAMAN]");
//   } else {
//     Serial.println("SEMUA SENSOR DHT GAGAL TERBACA! Periksa jalur 3.3V & GND.");
//   }

//   delay(2500);
// }
