// #include "DHT.h"

// #define DHTPIN 33
// #define DHTTYPE DHT22   // Ubah dari DHT11 ke DHT22

// DHT dht(DHTPIN, DHTTYPE);

// void setup() {
//   Serial.begin(115200);
//   dht.begin();

//   Serial.println("Monitoring Sensor Suhu Kandang");
// }

// void loop() {
//   float suhu = dht.readTemperature();
//   float kelembapan = dht.readHumidity();

//   if (isnan(suhu) || isnan(kelembapan)) {
//     Serial.println("Gagal membaca sensor!");
//     delay(2000);
//     return;
//   }

//   Serial.print("Suhu: ");
//   Serial.print(suhu);
//   Serial.println(" °C");

//   Serial.print("Kelembapan: ");
//   Serial.print(kelembapan);
//   Serial.println(" %");

//   Serial.println("-------------------");

//   delay(2000);
// }