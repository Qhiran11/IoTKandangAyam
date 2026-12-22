/*
 * ============================================================================
 * MODUL 02 — WI-FI DUAL MODE (AP LOKAL HP + STA RUMAH), DNS, mDNS & WAKTU NTP
 * ============================================================================
 */

void setupNetworkAndWebServer() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(LOCAL_AP_SSID, LOCAL_AP_PASSWORD);
  IPAddress apIp = WiFi.softAPIP();
  Serial.printf("[AP-HP] Wi-Fi Lokal Aktif! SSID: %s | Pass: %s | IP: %s\n",
                LOCAL_AP_SSID, LOCAL_AP_PASSWORD, apIp.toString().c_str());

  // DNS Captive Portal pada AP agar HP Android/iOS otomatis menawarkan buka dashboard
  dnsServer.start(53, "*", apIp);

  // Sambung ke Wi-Fi rumah (non-blocking) jika sudah pernah dikonfigurasi
  connectStaIfConfigured();

  // Rute Web Server Lokal (Port 80 — handler ada di 08_local_web_server.ino)
  webServer.on("/", HTTP_GET, handleHttpRoot);
  webServer.on("/api/status", HTTP_GET, handleHttpStatus);
  webServer.on("/api/control", HTTP_POST, handleHttpControl);
  webServer.on("/api/settings", HTTP_POST, handleHttpSettings);
  webServer.onNotFound([]() {
    webServer.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    webServer.send(302, "text/plain", "");
  });
  webServer.begin();
  Serial.println("[WEB-LOKAL] HTTP Server aktif pada port 80.");
}

void connectStaIfConfigured() {
  if (strlen(cfg.staSsid) > 0) {
    Serial.printf("[WIFI-STA] Menghubungkan ke Wi-Fi rumah: %s\n", cfg.staSsid);
    WiFi.begin(cfg.staSsid, cfg.staPass);
    lastWifiRetryMs = millis();
  } else {
    Serial.println("[WIFI-STA] Wi-Fi rumah belum diset — berjalan pada mode Monitor Lokal HP.");
  }
}

void checkWiFiResetButton() {
  if (digitalRead(PIN_BTN_WIFI_RESET) == LOW) {
    if (btnPressStartMs == 0) {
      btnPressStartMs = millis();
    } else if (millis() - btnPressStartMs >= 5000UL) {
      Serial.println("[WIFI] Reset tombol 5 detik -> Menghapus kredensial Wi-Fi STA...");
      cfg.staSsid[0] = '\0';
      cfg.staPass[0] = '\0';
      cfg.cloudEnabled = false;
      saveConfig();
      delay(400);
      ESP.restart();
    }
  } else {
    btnPressStartMs = 0;
  }
}

bool getCurrentMinutesOfDay(int& minutesOut) {
  struct tm ti;
  if (!getLocalTime(&ti, 10)) return false;
  minutesOut = (ti.tm_hour * 60) + ti.tm_min;
  return true;
}
