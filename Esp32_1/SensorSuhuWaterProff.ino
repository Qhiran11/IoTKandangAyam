// #include <OneWire.h>
// #include <DallasTemperature.h>

// #define PIN_DS18B20 4   // Pin D4 pada ESP32 Dev Module

// OneWire oneWire(PIN_DS18B20);
// DallasTemperature sensors(&oneWire);

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   sensors.begin();
//   Serial.println("Monitoring Sensor Suhu DS18B20 (Pin D4)");

//   int jumlahSensor = sensors.getDeviceCount();
//   Serial.print("Jumlah sensor terdeteksi: ");
//   Serial.println(jumlahSensor);
// }

// void loop() {
//   sensors.requestTemperatures();
//   float suhuC = sensors.getTempCByIndex(0);

//   if (suhuC == DEVICE_DISCONNECTED_C) {
//     Serial.println("ERROR: Sensor DS18B20 tidak terdeteksi! Cek kabel & resistor 4.7k ohm.");
//   } else {
//     Serial.print("Suhu DS18B20: ");
//     Serial.print(suhuC);
//     Serial.println(" °C");
//   }

//   delay(2000);
// }