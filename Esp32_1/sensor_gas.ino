// /*
//   ====================================================================
//   PROGRAM MONITORING SENSOR GAS KANDANG AYAM (MQ-135 / SENSOR GAS)
//   Mikrokontroler : ESP32 Dev Module
//   Pin Sensor     : D32 (GPIO 32 - Jalur ADC1 Channel 4, Aman Bersama Wi-Fi)
//   Koneksi Pin    :
//   - VCC Sensor  ➔ Pin 5V (Sensor MQ butuh 5V untuk pemanas internalnya)
//   - GND Sensor  ➔ Pin GND ESP32
//   - AO (Analog) ➔ Pin D32 ESP32
//   ====================================================================
// */

// #define PIN_GAS 32           // Pin D32 (ADC1_CH4)

// // Ambang batas (Threshold) kadar gas amonia/kandang ayam
// // (Silakan kalibrasi angkanya sesuai kondisi asli kandang Anda nanti)
// const int THRESHOLD_WASPADA = 1500;  // Mulai tercium bau gas / amonia
// const int THRESHOLD_BAHAYA  = 2500;  // Konsentrasi gas tinggi (membahayakan ayam)

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   // Konfigurasi ADC untuk ESP32
//   analogReadResolution(12);           // Resolusi 12-bit (nilai 0 sampai 4095)
//   analogSetAttenuation(ADC_11db);     // Rentang pembacaan tegangan penuh hingga ~3.3V

//   Serial.println("==================================================");
//   Serial.println("    SISTEM MONITORING GAS AMONIA KANDANG AYAM     ");
//   Serial.println("==================================================");
//   Serial.println("Pemanasan awal sensor (Preheating)...");
//   Serial.println("Catatan: Sensor gas MQ membutuhkan waktu pemanasan");
//   Serial.println("sekitar 20-60 detik agar pembacaan stabil.");
//   Serial.println("==================================================");
//   delay(2000);
// }

// void loop() {
//   // Membaca nilai analog mentah dari pin D32 (0 - 4095)
//   int nilaiADC = analogRead(PIN_GAS);

//   // Mengonversi nilai ADC ke estimasi Tegangan (0 - 3.3V)
//   float tegangan = (nilaiADC / 4095.0) * 3.3;

//   // Menampilkan data ke Serial Monitor
//   Serial.print("Nilai ADC Gas: ");
//   Serial.print(nilaiADC);
//   Serial.print(" | Tegangan: ");
//   Serial.print(tegangan, 2);
//   Serial.print(" V | Status: ");

//   // Logika Klasifikasi Kondisi Udara Kandang
//   if (nilaiADC < THRESHOLD_WASPADA) {
//     Serial.println("[ AMAN ] Udara kandang bersih.");
//   } 
//   else if (nilaiADC >= THRESHOLD_WASPADA && nilaiADC < THRESHOLD_BAHAYA) {
//     Serial.println("[ WASPADA ] Terdeteksi bau gas / amonia ringan.");
//     // (Di sini nanti bisa ditambahkan pemicu Relay Kipas Exhaust jika mau)
//   } 
//   else {
//     Serial.println("[ BAHAYA! ] Gas Amonia Tinggi! Ayam Terancam.");
//     Serial.println(">>> SEGERA NYALAKAN KIPAS EXHAUST! <<<");
//     // (Di sini nanti bisa ditambahkan pemicu Relay Kipas Exhaust ON)
//   }

//   Serial.println("--------------------------------------------------");
//   delay(2000); // Membaca data setiap 2 detik
// }