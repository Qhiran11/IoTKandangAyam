// /*
//   ============================================================================
//   DEBUG 06 — PENGUJIAN WI-FI AP LOKAL (192.168.4.1) & SCAN SINYAL 2.4 GHz
//   ============================================================================
//   Gunakan file ini untuk:
//   1. Mengecek kekuatan sinyal Wi-Fi 2.4 GHz rumah di lokasi kandang (RSSI dBm).
//   2. Memastikan Hotspot ESP32 ("BanuaManu-Test-AP") dan Web Server 192.168.4.1
//      bisa dibuka dari browser HP Android / iPhone.
//
//   Cara Pakai: Komentari file .ino lain -> Ctrl+A lalu Ctrl+/ pada tab ini -> Upload.
//   Serial Monitor: 115200 bps.
//   ============================================================================
// */
//
// #include <WiFi.h>
// #include <WebServer.h>
//
// const char* AP_SSID = "BanuaManu-Test-AP";
// const char* AP_PASS = "banuamanu123";
//
// WebServer server(80);
// unsigned long lastReportMs = 0;
//
// void handleRoot() {
//   String html = "<html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
//                 "<title>Test AP ESP32</title></head><body style='font-family:sans-serif;padding:20px'>"
//                 "<h2>OK! Browser HP Terhubung ke ESP32!</h2>"
//                 "<p>IP AP: <b>" + WiFi.softAPIP().toString() + "</b></p>"
//                 "<p>Uptime: <b>" + String(millis() / 1000) + " detik</b></p>"
//                 "<p>Jumlah HP Terhubung: <b>" + String(WiFi.softAPgetStationNum()) + "</b></p>"
//                 "<p><a href='/'>Refresh</a></p></body></html>";
//   server.send(200, "text/html", html);
//   Serial.println("[HTTP] Browser HP mengakses halaman http://192.168.4.1/ -> 200 OK");
// }
//
// void scanWiFiSekitar() {
//   Serial.println("\n[SCAN] Memindai jaringan Wi-Fi 2.4 GHz di sekitar kandang...");
//   int n = WiFi.scanNetworks();
//   if (n <= 0) {
//     Serial.println("[SCAN] Tidak ada jaringan Wi-Fi 2.4 GHz terdeteksi.");
//   } else {
//     Serial.print("[SCAN] Ditemukan "); Serial.print(n); Serial.println(" jaringan:");
//     for (int i = 0; i < n; i++) {
//       int rssi = WiFi.RSSI(i);
//       const char* mutu = (rssi >= -65) ? "KUAT" : (rssi >= -78) ? "CUKUP" : "LEMAH";
//       Serial.printf("  %2d) %-28s | %4d dBm [%s] | Ch %d\n",
//                     i + 1, WiFi.SSID(i).c_str(), rssi, mutu, WiFi.channel(i));
//     }
//   }
//   WiFi.scanDelete();
// }
//
// void setup() {
//   Serial.begin(115200);
//   delay(500);
//
//   WiFi.mode(WIFI_AP_STA);
//   WiFi.softAP(AP_SSID, AP_PASS);
//
//   Serial.println("============================================================");
//   Serial.println("   DEBUG WI-FI AP LOKAL HP & SCAN SINYAL 2.4 GHz KANDANG    ");
//   Serial.println("============================================================");
//   Serial.print("SSID AP  : "); Serial.println(AP_SSID);
//   Serial.print("Password : "); Serial.println(AP_PASS);
//   Serial.print("URL HP   : http://"); Serial.println(WiFi.softAPIP());
//   Serial.println("Ketik 'SCAN' di Serial Monitor untuk memindai ulang Wi-Fi.");
//
//   scanWiFiSekitar();
//
//   server.on("/", handleRoot);
//   server.begin();
//   Serial.println("[HTTP] Web Server uji aktif di port 80.");
// }
//
// void loop() {
//   server.handleClient();
//
//   if (millis() - lastReportMs >= 5000UL) {
//     lastReportMs = millis();
//     Serial.printf("[AP-STATUS] Uptime: %lus | HP Terhubung ke AP: %d | IP: %s\n",
//                   millis() / 1000UL,
//                   WiFi.softAPgetStationNum(),
//                   WiFi.softAPIP().toString().c_str());
//   }
//
//   if (Serial.available()) {
//     String cmd = Serial.readStringUntil('\n');
//     cmd.trim();
//     cmd.toUpperCase();
//     if (cmd == "SCAN") scanWiFiSekitar();
//   }
// }
