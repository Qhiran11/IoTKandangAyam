/*
 * ============================================================================
 * MODUL 02 - SMART TIMED HOTSPOT AP, WI-FI STA, mDNS, TOMBOL D14 & NTP (v3.0)
 * ============================================================================
 * Perilaku Smart Hotspot AP:
 *   1. Saat boot, Hotspot AP menyala selama AP_INITIAL_TIMEOUT_SEC (default 5 mnt).
 *   2. Selama ada HP yang konek / aktif membuka web, timer otomatis diperpanjang
 *      (maksimal AP_MAX_SESSION_SEC = 30 menit agar tidak pernah nyala selamanya).
 *   3. Setelah HP putus & idle selama AP_CLIENT_GRACE_SEC (60 dtk), Hotspot AP
 *      OTOMATIS DIMATIKAN!
 *      - Jika Wi-Fi rumah diset -> pindah ke WIFI_STA (hemat beban RF/CPU).
 *      - Jika Wi-Fi rumah kosong -> pindah ke WIFI_OFF (radio mati penuh, super dingin!).
 *   4. Cara menyalakan lagi kapan saja:
 *      - Tekan singkat tombol D14 (0.3 - 3 detik) -> nyalakan AP 5 menit.
 *      - Tekan tahan tombol D14 (>= 5 detik)      -> reset Wi-Fi STA & nyalakan AP.
 *      - Ketik "AP_ON" di Serial Monitor (saat ENABLE_SERIAL_DEBUG aktif).
 *      - Otomatis bangkit sekali jika Wi-Fi rumah putus > 5 menit.
 * ============================================================================
 */

void initNetworkSubsystem() {
  registerWebRoutes();
  startHotspot("BOOT", AP_INITIAL_TIMEOUT_SEC);
  connectStaIfConfigured();
}

void startHotspot(const char* reason, unsigned long durationSec) {
  unsigned long now = millis();
  bool hasSta = (strlen(cfg.staSsid) > 0);

  WiFi.mode(hasSta ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(LOCAL_AP_SSID, LOCAL_AP_PASSWORD);
  IPAddress apIp = WiFi.softAPIP();

  dnsServer.start(53, "*", apIp);

  if (!apState.webServerActive) {
    webServer.begin();
    apState.webServerActive = true;
  }

  apState.apActive        = true;
  apState.apStartedMs     = now;
  apState.apDeadlineMs    = now + (durationSec * 1000UL);
  apState.lastClientActMs = now;

  DBG_PRINTF("[AP] Hotspot ON (%s) | SSID: %s | IP: %s | Durasi: %lu dtk\n",
             reason, LOCAL_AP_SSID, apIp.toString().c_str(), durationSec);

  if (hasSta && WiFi.status() != WL_CONNECTED) {
    WiFi.begin(cfg.staSsid, cfg.staPass);
  }
}

void extendHotspot(unsigned long extraSec) {
  if (!apState.apActive) return;
  unsigned long now = millis();
  unsigned long maxCapMs = apState.apStartedMs + (AP_MAX_SESSION_SEC * 1000UL);
  unsigned long newDeadline = now + (extraSec * 1000UL);

  if ((long)(newDeadline - maxCapMs) > 0) {
    newDeadline = maxCapMs;
  }
  if ((long)(newDeadline - apState.apDeadlineMs) > 0) {
    apState.apDeadlineMs = newDeadline;
  }
  apState.lastClientActMs = now;
}

void stopHotspot(const char* reason) {
  if (!apState.apActive) return;

  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  apState.apActive = false;

  bool hasSta = (strlen(cfg.staSsid) > 0);
  if (hasSta) {
    // Pertahankan hanya mode klien Wi-Fi rumah (jauh lebih ringan!)
    WiFi.mode(WIFI_STA);
    DBG_PRINTF("[AP] Hotspot OFF (%s) -> Mode WIFI_STA (hemat beban ESP32).\n", reason);
  } else {
    // Tidak ada Wi-Fi rumah -> matikan radio Wi-Fi & HTTP Server sepenuhnya!
    if (apState.webServerActive) {
      webServer.stop();
      apState.webServerActive = false;
    }
    WiFi.mode(WIFI_OFF);
    DBG_PRINTF("[AP] Hotspot OFF (%s) -> Mode WIFI_OFF (hemat daya & chip dingin!).\n", reason);
    DBG_PRINTLN("[AP] Tekan singkat tombol D14 (atau ketik AP_ON) untuk menyalakan lagi.");
  }
}

uint32_t getHotspotRemainingSec() {
  if (!apState.apActive) return 0;
  long diff = (long)(apState.apDeadlineMs - millis());
  return (diff > 0) ? (uint32_t)(diff / 1000L) : 0;
}

void connectStaIfConfigured() {
  if (strlen(cfg.staSsid) > 0) {
    DBG_PRINTF("[WIFI-STA] Menghubungkan ke Wi-Fi rumah: %s\n", cfg.staSsid);
    WiFi.begin(cfg.staSsid, cfg.staPass);
    lastWifiRetryMs = millis();
  } else {
    DBG_PRINTLN("[WIFI-STA] Wi-Fi rumah belum diset (mode lokal/offline).");
  }
}

void maintainHotspotAndWiFi() {
  unsigned long now = millis();

  // --- 1. Siklus Hidup Smart Timed Hotspot AP ---
  if (apState.apActive) {
    uint8_t clients = WiFi.softAPgetStationNum();
    unsigned long sessionElapsed = now - apState.apStartedMs;

    if (sessionElapsed >= (AP_MAX_SESSION_SEC * 1000UL)) {
      stopHotspot("MAX_SESSION_CAP");
    } else if (clients > 0) {
      // Selama ada HP tersambung, beri grace period setelah HP keluar
      extendHotspot(AP_CLIENT_GRACE_SEC);
    } else if ((long)(now - apState.apDeadlineMs) >= 0) {
      stopHotspot("IDLE_TIMEOUT");
    }
  }

  // --- 2. Pengelolaan Wi-Fi Rumah (STA), mDNS, NTP & Cloud ---
  if (strlen(cfg.staSsid) == 0) {
    apState.staDownSinceMs = 0;
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (apState.staDownSinceMs == 0) {
      apState.staDownSinceMs = now;
    }

    // Reconnect STA non-blocking setiap WIFI_RETRY_INTERVAL_MS
    if (now - lastWifiRetryMs >= WIFI_RETRY_INTERVAL_MS) {
      lastWifiRetryMs = now;
      if (WiFi.getMode() == WIFI_OFF) {
        WiFi.mode(WIFI_STA);
      }
      DBG_PRINTF("[WIFI-STA] Menyambung ulang ke %s...\n", cfg.staSsid);
      WiFi.begin(cfg.staSsid, cfg.staPass);
    }

    // Jika Wi-Fi rumah putus > 5 menit & AP mati, bangunkan AP sekali (cooldown 30 mnt)
    bool canAutoWake = (apState.lastAutoWakeMs == 0) ||
                       (now - apState.lastAutoWakeMs >= STA_FAIL_WAKE_COOLDOWN_SEC * 1000UL);
    if (!apState.apActive && canAutoWake &&
        (now - apState.staDownSinceMs >= STA_FAIL_WAKE_AP_SEC * 1000UL)) {
      apState.lastAutoWakeMs = now;
      startHotspot("STA_PUTUS_DARURAT", AP_INITIAL_TIMEOUT_SEC);
    }
    return;
  }

  // STA tersambung!
  apState.staDownSinceMs = 0;

  if (!apState.webServerActive) {
    webServer.begin();
    apState.webServerActive = true;
  }

  if (!mdnsStarted) {
    if (MDNS.begin(MDNS_HOSTNAME)) {
      mdnsStarted = true;
      DBG_PRINTF("[mDNS] Aktif: http://%s.local (IP STA: %s)\n",
                 MDNS_HOSTNAME, WiFi.localIP().toString().c_str());
    }
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER_1, NTP_SERVER_2);
  }

  if (!ntpSynced) {
    struct tm ti;
    if (getLocalTime(&ti, 20)) {
      ntpSynced = true;
      DBG_PRINTF("[NTP] Sinkron: %02d:%02d:%02d\n", ti.tm_hour, ti.tm_min, ti.tm_sec);
    }
  }

  if (cfg.cloudEnabled && (now - lastTelemetryMs >= TELEMETRY_INTERVAL_MS)) {
    lastTelemetryMs = now;
    sendTelemetryAndSyncConfig();
  }
}

void checkApResetButton() {
  unsigned long now = millis();
  bool pressed = (digitalRead(PIN_BTN_AP_RESET) == LOW);

  if (pressed) {
    if (btnPressStartMs == 0) {
      btnPressStartMs = now;
      btnLongHandled  = false;
    } else if (!btnLongHandled && (now - btnPressStartMs >= 5000UL)) {
      // Tahan >= 5 detik -> Reset Wi-Fi rumah & nyalakan AP
      btnLongHandled = true;
      DBG_PRINTLN("[BTN-D14] Tahan 5 dtk -> Reset Wi-Fi STA & nyalakan Hotspot AP!");
      cfg.staSsid[0]   = '\0';
      cfg.staPass[0]   = '\0';
      cfg.cloudEnabled = false;
      saveConfig();
      WiFi.disconnect(true);
      startHotspot("RESET_WIFI_BTN", AP_INITIAL_TIMEOUT_SEC);
    }
  } else {
    if (btnPressStartMs != 0 && !btnLongHandled) {
      unsigned long held = now - btnPressStartMs;
      if (held >= 250UL && held < 4500UL) {
        // Tekan singkat (0.25 - 4.5 dtk) -> Bangunkan / Perpanjang Hotspot AP!
        if (!apState.apActive) {
          startHotspot("TOMBOL_D14", AP_INITIAL_TIMEOUT_SEC);
        } else {
          extendHotspot(AP_INITIAL_TIMEOUT_SEC);
          DBG_PRINTF("[BTN-D14] Hotspot diperpanjang (%lu dtk).\n",
                     (unsigned long)getHotspotRemainingSec());
        }
      }
    }
    btnPressStartMs = 0;
    btnLongHandled  = false;
  }
}

bool getCurrentMinutesOfDay(int& minutesOut) {
  struct tm ti;
  if (!getLocalTime(&ti, 10)) return false;
  minutesOut = (ti.tm_hour * 60) + ti.tm_min;
  return true;
}
