/*
 * ============================================================================
 * MODUL 02 — WI-FI CAPTIVE PORTAL, TOMBOL RESET WI-FI & WAKTU NTP
 * ============================================================================
 * Bagian dari sketch ESP32_MainController (BanuaManu Smart Layer Coop v2.0).
 * ============================================================================
 */

// ============================================================================
// WI-FI SETUP (CAPTIVE PORTAL UNTUK PENGGUNA RUMAHAN)
// ============================================================================
void setupWiFi() {
  WiFi.mode(WIFI_STA);

#if USE_WIFI_MANAGER
  WiFiManager wm;
  wm.setConfigPortalTimeout(AP_PORTAL_TIMEOUT_S);
  wm.setConnectTimeout(20);

  // Parameter tambahan di Captive Portal agar pemilik rumah bisa isi ID Kandang & Token
  WiFiManagerParameter pDevId("dev_id", "ID Kandang (dari banuamanu.id)", cfg.deviceId, sizeof(cfg.deviceId) - 1);
  WiFiManagerParameter pApiKey("api_key", "API Key Perangkat", cfg.apiKey, sizeof(cfg.apiKey) - 1);
  wm.addParameter(&pDevId);
  wm.addParameter(&pApiKey);

  Serial.println("[WIFI] Menghubungkan Wi-Fi (atau buka portal BanuaManu-Coop-Setup)...");
  if (wm.autoConnect(AP_SETUP_SSID, AP_SETUP_PASSWORD)) {
    Serial.print("[WIFI] Terhubung! IP: ");
    Serial.println(WiFi.localIP());

    // Simpan jika pengguna mengubah ID/API Key lewat portal
    if (strcmp(cfg.deviceId, pDevId.getValue()) != 0 ||
        strcmp(cfg.apiKey, pApiKey.getValue()) != 0) {
      strncpy(cfg.deviceId, pDevId.getValue(), sizeof(cfg.deviceId) - 1);
      strncpy(cfg.apiKey, pApiKey.getValue(), sizeof(cfg.apiKey) - 1);
      saveConfig();
    }
  } else {
    Serial.println("[WIFI] Portal timeout — masuk mode OFFLINE-FIRST! Otomatisasi kandang tetap aktif.");
  }
#else
  Serial.printf("[WIFI] Menghubungkan ke %s...\n", STATIC_WIFI_SSID);
  WiFi.begin(STATIC_WIFI_SSID, STATIC_WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000UL) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WIFI] Terhubung! IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("[WIFI] Gagal konek — jalan mode OFFLINE-FIRST.");
  }
#endif
}

// ============================================================================
// TOMBOL FISIK RESET WI-FI (TAHAN 5 DETIK PADA PIN_BTN_WIFI_RESET)
// ============================================================================
void checkWiFiResetButton() {
  if (digitalRead(PIN_BTN_WIFI_RESET) == LOW) {
    if (btnPressStartMs == 0) {
      btnPressStartMs = millis();
    } else if (millis() - btnPressStartMs >= 5000UL) {
      Serial.println("[WIFI] Tombol reset ditahan 5 detik — menghapus kredensial Wi-Fi & restart...");
#if USE_WIFI_MANAGER
      WiFiManager wm;
      wm.resetSettings();
#endif
      delay(500);
      ESP.restart();
    }
  } else {
    btnPressStartMs = 0;
  }
}

// ============================================================================
// HELPER WAKTU NTP UNTUK JADWAL FOTOPERIOD AYAM PETELUR
// ============================================================================
bool getCurrentMinutesOfDay(int& minutesOut) {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10)) return false;
  minutesOut = (timeinfo.tm_hour * 60) + timeinfo.tm_min;
  return true;
}
