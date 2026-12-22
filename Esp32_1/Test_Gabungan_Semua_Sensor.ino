// /*
//   ============================================================================
//   DEBUG 07 — PENGUJIAN GABUNGAN SELURUH SENSOR v2.1 (TANPA WI-FI & RELAY)
//   ============================================================================
//   Gunakan file ini sebagai langkah verifikasi akhir seluruh kabel sensor
//   sebelum meng-upload firmware utama (firmware_v2/ESP32_MainController)!
//   Cara Pakai: Komentari file .ino lain -> Ctrl+A lalu Ctrl+/ pada tab ini -> Upload.
//   Serial Monitor: 115200 bps.
//
//   Cakupan Peta Pin v2.1:
//   - 4x DHT (D33, D18, D19, D21)       | VCC 3.3V
//   - 1x DS18B20 Waterproof (D4)        | VCC 3.3V + Pull-Up 4.7kOhm ke 3.3V
//   - 1x Gas MQ-135 / MQ-137 (D32 ADC1) | VCC 5V + Voltage Divider 1k/2k
//   - 1x Ultrasonik (D25 TRIG, D26 ECHO)| VCC 5V + Voltage Divider 1k/2k pada ECHO
//   - 1x Float Switch (D27) & Reset (D14)| INPUT_PULLUP ke GND
//   ============================================================================
// */
//
// #include "DHT.h"
// #include <OneWire.h>
// #include <DallasTemperature.h>
//
// // Pin Sensor v2.1
// #define PIN_DHT_1       33
// #define PIN_DHT_2       18
// #define PIN_DHT_3       19
// #define PIN_DHT_4       21
// #define PIN_DS18B20      4
// #define PIN_GAS_AO      32
// #define PIN_US_TRIG     25
// #define PIN_US_ECHO     26
// #define PIN_FLOAT_FULL  27
// #define PIN_BTN_RESET   14
//
// // Ubah ke DHT11 jika modul Anda bukan cangkang biru protokol 16-bit PCB V182
// #define DHT_TYPE_ALL    DHT22
//
// const float TANK_FULL_CM  = 25.0f;
// const float TANK_EMPTY_CM = 55.0f;
//
// DHT dht1(PIN_DHT_1, DHT_TYPE_ALL);
// DHT dht2(PIN_DHT_2, DHT_TYPE_ALL);
// DHT dht3(PIN_DHT_3, DHT_TYPE_ALL);
// DHT dht4(PIN_DHT_4, DHT_TYPE_ALL);
// DHT* dhtList[4] = { &dht1, &dht2, &dht3, &dht4 };
// const int DHT_PINS[4] = { PIN_DHT_1, PIN_DHT_2, PIN_DHT_3, PIN_DHT_4 };
//
// OneWire oneWire(PIN_DS18B20);
// DallasTemperature ds18(&oneWire);
//
// float bacaUltrasonikMedianCm() {
//   float vals[5];
//   int cnt = 0;
//   for (int i = 0; i < 5; i++) {
//     digitalWrite(PIN_US_TRIG, LOW);  delayMicroseconds(5);
//     digitalWrite(PIN_US_TRIG, HIGH); delayMicroseconds(20);
//     digitalWrite(PIN_US_TRIG, LOW);
//     unsigned long dur = pulseIn(PIN_US_ECHO, HIGH, 25000UL);
//     if (dur > 0) {
//       float cm = (dur * 0.0343f) / 2.0f;
//       if (cm >= 3.0f && cm <= 200.0f) vals[cnt++] = cm;
//     }
//     delay(30);
//   }
//   if (cnt < 3) return NAN;
//   for (int i = 1; i < cnt; i++) {
//     float k = vals[i]; int j = i - 1;
//     while (j >= 0 && vals[j] > k) { vals[j + 1] = vals[j]; j--; }
//     vals[j + 1] = k;
//   }
//   return vals[cnt / 2];
// }
//
// void setup() {
//   Serial.begin(115200);
//   delay(800);
//
//   analogReadResolution(12);
//   analogSetAttenuation(ADC_11db);
//
//   for (int i = 0; i < 4; i++) {
//     pinMode(DHT_PINS[i], INPUT_PULLUP);
//     dhtList[i]->begin();
//   }
//   ds18.begin();
//   pinMode(PIN_US_TRIG, OUTPUT);
//   digitalWrite(PIN_US_TRIG, LOW);
//   pinMode(PIN_US_ECHO, INPUT);
//   pinMode(PIN_FLOAT_FULL, INPUT_PULLUP);
//   pinMode(PIN_BTN_RESET, INPUT_PULLUP);
//
//   Serial.println("================================================================");
//   Serial.println("      DEBUG GABUNGAN SEMUA SENSOR KANDANG AYAM (PIN v2.1)       ");
//   Serial.println("================================================================");
//   Serial.print("DS18B20 pada D4 terdeteksi: "); Serial.println(ds18.getDeviceCount());
//   delay(1500);
// }
//
// void loop() {
//   Serial.println("\n================ LAPORAN SEMUA SENSOR (v2.1) ================");
//
//   // 1. 4x DHT
//   float tSum = 0, hSum = 0; int okDht = 0;
//   for (int i = 0; i < 4; i++) {
//     float t = dhtList[i]->readTemperature();
//     float h = dhtList[i]->readHumidity();
//     Serial.printf("DHT #%d (D%d)    : ", i + 1, DHT_PINS[i]);
//     if (isnan(t) || isnan(h)) {
//       Serial.println("ERROR / TIDAK TERDETEKSI");
//     } else {
//       Serial.printf("%.1f C | %.1f%%\n", t, h);
//       tSum += t; hSum += h; okDht++;
//     }
//   }
//   if (okDht > 0) {
//     float avgT = tSum / okDht, avgH = hSum / okDht;
//     float thi  = (1.8f * avgT + 32.0f) - (0.55f - 0.0055f * avgH) * (1.8f * avgT - 26.0f);
//     Serial.printf("Rata-Rata DHT : %.1f C | %.1f%% | THI: %.1f (%d/4 aktif)\n", avgT, avgH, thi, okDht);
//   }
//
//   // 2. 1x DS18B20 Waterproof
//   ds18.requestTemperatures();
//   float dsT = ds18.getTempCByIndex(0);
//   Serial.print("DS18B20 (D4)  : ");
//   if (dsT == DEVICE_DISCONNECTED_C || dsT <= -5.0f || dsT >= 65.0f) {
//     Serial.println("ERROR (Cek kabel & pull-up 4.7kOhm ke 3.3V!)");
//   } else {
//     Serial.printf("%.2f C\n", dsT);
//   }
//
//   // 3. Sensor Gas MQ (16x oversampling)
//   long gSum = 0;
//   for (int i = 0; i < 16; i++) { gSum += analogRead(PIN_GAS_AO); delayMicroseconds(180); }
//   int gAdc = gSum / 16;
//   float gVolt = (gAdc / 4095.0f) * 3.3f;
//   Serial.printf("Gas MQ (D32)  : %d ADC (%.2f V) [%s]\n",
//                 gAdc, gVolt,
//                 gAdc >= 2400 ? "BAHAYA" : (gAdc >= 1500 ? "WASPADA" : "AMAN"));
//
//   // 4. Sensor Ultrasonik Air Minum
//   float cm = bacaUltrasonikMedianCm();
//   Serial.print("Ultrasonik    : ");
//   if (isnan(cm)) {
//     Serial.println("ERROR / BELUM TERPASANG");
//   } else {
//     float pct = constrain(((TANK_EMPTY_CM - cm) / (TANK_EMPTY_CM - TANK_FULL_CM)) * 100.0f, 0.0f, 100.0f);
//     Serial.printf("%.1f cm | Level Air: %.1f%%\n", cm, pct);
//   }
//
//   // 5. Float Switch & Tombol Reset
//   Serial.printf("Float [D27]   : %s  |  Tombol Reset [D14]: %s\n",
//                 digitalRead(PIN_FLOAT_FULL) == LOW ? "PENUH (LOW)" : "NORMAL (HIGH)",
//                 digitalRead(PIN_BTN_RESET)  == LOW ? "DITEKAN" : "DILEPAS");
//   Serial.println("=============================================================");
//
//   delay(2500);
// }
