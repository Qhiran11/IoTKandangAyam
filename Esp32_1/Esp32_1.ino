// // Pin RX2 (D16) dan TX2 (D17)
// #define RX2_PIN 17
// #define TX2_PIN 16

// void setup() {
//   Serial.begin(115200);
//   Serial2.begin(9600, SERIAL_8N1, RX2_PIN, TX2_PIN);

//   Serial.println("ESP32 siap mengirim perintah ke Arduino Uno...");
//   delay(2000);
// }

// void loop() {
//   kirimPerintah("R1:1");
//   delay(1000);
//   kirimPerintah("R2:1");
//   delay(1000);
//   kirimPerintah("R3:1");
//   delay(1000);
//   kirimPerintah("R4:1");
//   delay(2000);

//   kirimPerintah("ALL:0");
//   delay(2000);

//   kirimPerintah("ALL:1");
//   delay(2000);

//   kirimPerintah("ALL:0");
//   delay(2000);
// }

// void kirimPerintah(String cmd) {
//   Serial2.println(cmd);
//   Serial.print("Kirim ke Uno: ");
//   Serial.println(cmd);

//   unsigned long waktuMulai = millis();
//   while (millis() - waktuMulai < 200) {
//     if (Serial2.available()) {
//       String balasan = Serial2.readStringUntil('\n');
//       balasan.trim();
//       Serial.print("Balasan Uno: ");
//       Serial.println(balasan);
//       break;
//     }
//   }
// }