/*
 * ============================================================================
 * MODUL 02 - DUAL-CORE FREERTOS NETWORK, SMART 60S LOCALHOST, STA & NTP (v4.1)
 * ============================================================================
 * Berjalan di CORE 0 (LocalWebTask & CloudSyncTask):
 *   - Terpisah 100% dari Core 1 (sensor DHT22/Ultrasonik) -> BEBAS LAG & FREEZE!
 *   - Smart Timer 60 Detik:
 *       1. Saat boot (AP_START_ON_BOOT = false), Hotspot MATI TOTAL (0 beban).
 *       2. Tekan Push Button D14 singkat -> Localhost ON 60 dtk (cfg.apDurationSec).
 *       3. Selama pengguna aktif membuka/klik/ketik/simpan di Web HP, timer
 *          otomatis me-reset ke 60 dtk (batas keras 15 menit per sesi).
 *       4. Begitu idle 60 dtk (atau tombol "Matikan AP" ditekan) -> AP MATI!
 *   - CloudSyncTask otomatis jeda saat Localhost AP aktif melayani HP agar
 *     handshake TLS tidak pernah mengganggu responsivitas browser HP.
 * ============================================================================
 */

void postNetCommand(NetCmdType type, const char* reason) {
  if (!xNetCmdQueue) return;
  NetCmd cmd;
  cmd.type = type;
  strncpy(cmd.reason, reason ? reason : "", sizeof(cmd.reason) - 1);
  cmd.reason[sizeof(cmd.reason) - 1] = '\0';
  xQueueSend(xNetCmdQueue, &cmd, 0);
}

void initNetworkSubsystem() {
  registerWebRoutes();

  char ssidCopy[64];
  uint16_t apDur = DEFAULT_AP_DURATION_SEC;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  strncpy(ssidCopy, cfg.staSsid, sizeof(ssidCopy) - 1);
  ssidCopy[sizeof(ssidCopy) - 1] = '\0';
  apDur = cfg.apDurationSec;
  xSemaphoreGive(xStateMutex);

#if AP_START_ON_BOOT
  startHotspot("BOOT", apDur);
  connectStaIfConfigured();
#else
  if (strlen(ssidCopy) > 0) {
    WiFi.mode(WIFI_STA);
    connectStaIfConfigured();
  } else {
    WiFi.mode(WIFI_OFF);
    DBG_PRINTLN("[AP] Mode On-Demand: Localhost OFF saat boot (tekan tombol D14 untuk ON 60 dtk).");
  }
#endif
}

void startHotspot(const char* reason, unsigned long durationSec) {
  unsigned long now = millis();
  bool hasSta = false;
  char ssidCopy[64], passCopy[64];

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  hasSta = (strlen(cfg.staSsid) > 0);
  strncpy(ssidCopy, cfg.staSsid, sizeof(ssidCopy) - 1); ssidCopy[sizeof(ssidCopy) - 1] = '\0';
  strncpy(passCopy, cfg.staPass, sizeof(passCopy) - 1); passCopy[sizeof(passCopy) - 1] = '\0';
  xSemaphoreGive(xStateMutex);

  WiFi.mode(hasSta ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(LOCAL_AP_SSID, LOCAL_AP_PASSWORD);
  IPAddress apIp = WiFi.softAPIP();

  dnsServer.start(53, "*", apIp);

  bool startSrv = false;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (!apState.webServerActive) {
    startSrv = true;
    apState.webServerActive = true;
  }
  apState.apActive     = true;
  apState.apStartedMs  = now;
  apState.apDeadlineMs = now + (durationSec * 1000UL);
  apState.apClients    = (uint8_t)WiFi.softAPgetStationNum();
  xSemaphoreGive(xStateMutex);

  if (startSrv) webServer.begin();

  DBG_PRINTF("[AP] Localhost ON (%s) | SSID: %s | IP: %s | Smart Timer: %lu dtk\n",
             reason, LOCAL_AP_SSID, apIp.toString().c_str(), durationSec);

  if (hasSta && WiFi.status() != WL_CONNECTED) {
    WiFi.begin(ssidCopy, passCopy);
  }
}

void extendHotspot(unsigned long extraSec) {
  unsigned long now = millis();
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (apState.apActive) {
    unsigned long hardCapMs   = apState.apStartedMs + (AP_MAX_HARD_CAP_SEC * 1000UL);
    unsigned long newDeadline = now + (extraSec * 1000UL);
    if ((long)(newDeadline - hardCapMs) > 0) newDeadline = hardCapMs;
    if ((long)(newDeadline - apState.apDeadlineMs) > 0) apState.apDeadlineMs = newDeadline;
  }
  xSemaphoreGive(xStateMutex);
}

// Smart Timer: panggil saat pengguna aktif berinteraksi di Web HP
void touchSmartHotspot(const char* reason) {
  (void)reason;
  unsigned long now = millis();
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (apState.apActive) {
    unsigned long hardCapMs   = apState.apStartedMs + (AP_MAX_HARD_CAP_SEC * 1000UL);
    unsigned long newDeadline = now + ((unsigned long)cfg.apDurationSec * 1000UL);
    if ((long)(newDeadline - hardCapMs) > 0) newDeadline = hardCapMs;
    if ((long)(newDeadline - apState.apDeadlineMs) > 0) apState.apDeadlineMs = newDeadline;
  }
  xSemaphoreGive(xStateMutex);
}

void stopHotspot(const char* reason) {
  bool wasActive = false;
  bool hasSta    = false;
  bool stopSrv   = false;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  wasActive = apState.apActive;
  hasSta    = (strlen(cfg.staSsid) > 0);
  if (wasActive) {
    apState.apActive  = false;
    apState.apClients = 0;
    if (!hasSta && apState.webServerActive) {
      apState.webServerActive = false;
      stopSrv = true;
    }
  }
  xSemaphoreGive(xStateMutex);

  if (!wasActive) return;

  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  if (stopSrv) webServer.stop();

  if (hasSta) {
    WiFi.mode(WIFI_STA);
    DBG_PRINTF("[AP] Localhost OFF (%s) -> Mode WIFI_STA (hemat beban ESP32).\n", reason);
  } else {
    WiFi.mode(WIFI_OFF);
    DBG_PRINTF("[AP] Localhost OFF (%s) -> Mode WIFI_OFF (tekan tombol D14 untuk ON lagi).\n", reason);
  }
}

uint32_t getHotspotRemainingSec() {
  uint32_t rem = 0;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (apState.apActive) {
    long diff = (long)(apState.apDeadlineMs - millis());
    rem = (diff > 0) ? (uint32_t)(diff / 1000L) : 0;
  }
  xSemaphoreGive(xStateMutex);
  return rem;
}

void connectStaIfConfigured() {
  char ssidCopy[64], passCopy[64];
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  strncpy(ssidCopy, cfg.staSsid, sizeof(ssidCopy) - 1); ssidCopy[sizeof(ssidCopy) - 1] = '\0';
  strncpy(passCopy, cfg.staPass, sizeof(passCopy) - 1); passCopy[sizeof(passCopy) - 1] = '\0';
  xSemaphoreGive(xStateMutex);

  if (strlen(ssidCopy) > 0) {
    DBG_PRINTF("[WIFI-STA] Menghubungkan ke Wi-Fi rumah: %s\n", ssidCopy);
    WiFi.begin(ssidCopy, passCopy);
    lastWifiRetryMs = millis();
  }
}

static void processNetCommands() {
  NetCmd cmd;
  while (xQueueReceive(xNetCmdQueue, &cmd, 0) == pdTRUE) {
    uint16_t apDur = DEFAULT_AP_DURATION_SEC;
    bool apNow = false;
    int8_t gmt = DEFAULT_GMT_OFFSET_HR;
    char ssidCopy[64], passCopy[64];

    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    apDur = cfg.apDurationSec;
    apNow = apState.apActive;
    gmt   = cfg.gmtOffsetHr;
    strncpy(ssidCopy, cfg.staSsid, sizeof(ssidCopy) - 1); ssidCopy[sizeof(ssidCopy) - 1] = '\0';
    strncpy(passCopy, cfg.staPass, sizeof(passCopy) - 1); passCopy[sizeof(passCopy) - 1] = '\0';
    xSemaphoreGive(xStateMutex);

    switch (cmd.type) {
      case NET_CMD_AP_START:
        if (!apNow) startHotspot(cmd.reason, apDur);
        else        extendHotspot(apDur);
        break;
      case NET_CMD_AP_EXTEND:
        if (apNow) {
          extendHotspot(apDur);
          DBG_PRINTF("[AP] Smart Timer diperpanjang (%s) -> sisa %lu dtk.\n",
                     cmd.reason, (unsigned long)getHotspotRemainingSec());
        } else {
          startHotspot(cmd.reason, apDur);
        }
        break;
      case NET_CMD_AP_STOP:
        stopHotspot(cmd.reason);
        break;
      case NET_CMD_WIFI_RESET:
        DBG_PRINTLN("[BTN-D14] Tahan 5 dtk -> Reset Wi-Fi STA & nyalakan Localhost!");
        xSemaphoreTake(xStateMutex, portMAX_DELAY);
        cfg.staSsid[0]   = '\0';
        cfg.staPass[0]   = '\0';
        cfg.cloudEnabled = false;
        xSemaphoreGive(xStateMutex);
        saveConfig();
        WiFi.disconnect(true);
        startHotspot("RESET_WIFI_BTN", apDur);
        break;
      case NET_CMD_WIFI_RECONNECT:
        if (strlen(ssidCopy) > 0) {
          WiFi.mode(apNow ? WIFI_AP_STA : WIFI_STA);
          WiFi.begin(ssidCopy, passCopy);
          lastWifiRetryMs = millis();
          DBG_PRINTF("[WIFI-STA] Menyambung ke %s...\n", ssidCopy);
        } else {
          WiFi.disconnect(true);
          if (!apNow) WiFi.mode(WIFI_OFF);
          DBG_PRINTLN("[WIFI-STA] Kredensial Wi-Fi STA dihapus.");
        }
        break;
      case NET_CMD_TZ_UPDATE:
        if (WiFi.status() == WL_CONNECTED) {
          ntpSynced = false;
          configTime((long)gmt * 3600L, 0, NTP_SERVER_1, NTP_SERVER_2);
        }
        break;
      case NET_CMD_CLOUD_SEND_NOW:
        xSemaphoreTake(xStateMutex, portMAX_DELAY);
        health.cloudNextTryMs = 0;
        xSemaphoreGive(xStateMutex);
        gForceCloudNow = true;
        break;
      default:
        break;
    }
  }
}

void maintainHotspotAndWiFi() {
  unsigned long now = millis();

  // 1. Evaluasi Smart Timer Localhost AP
  bool doStopHard = false;
  bool doStopIdle = false;
  bool hasSta     = false;
  int8_t gmt      = DEFAULT_GMT_OFFSET_HR;
  char ssidCopy[64], passCopy[64];

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (apState.apActive) {
    apState.apClients = (uint8_t)WiFi.softAPgetStationNum();
    unsigned long sessionElapsed = now - apState.apStartedMs;
    if (sessionElapsed >= (AP_MAX_HARD_CAP_SEC * 1000UL)) {
      doStopHard = true;
    } else if ((long)(now - apState.apDeadlineMs) >= 0) {
      doStopIdle = true;
    }
  }
  hasSta = (strlen(cfg.staSsid) > 0);
  gmt    = cfg.gmtOffsetHr;
  strncpy(ssidCopy, cfg.staSsid, sizeof(ssidCopy) - 1); ssidCopy[sizeof(ssidCopy) - 1] = '\0';
  strncpy(passCopy, cfg.staPass, sizeof(passCopy) - 1); passCopy[sizeof(passCopy) - 1] = '\0';
  xSemaphoreGive(xStateMutex);

  if (doStopHard)      stopHotspot("HARD_CAP_15M");
  else if (doStopIdle) stopHotspot("SMART_IDLE_OFF");

  // 2. Pengelolaan Wi-Fi Rumah (STA), mDNS & NTP
  if (!hasSta) return;

  if (WiFi.status() != WL_CONNECTED) {
    if (now - lastWifiRetryMs >= WIFI_RETRY_INTERVAL_MS) {
      lastWifiRetryMs = now;
      if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
      DBG_PRINTF("[WIFI-STA] Menyambung ulang ke %s...\n", ssidCopy);
      WiFi.begin(ssidCopy, passCopy);
    }
    return;
  }

  bool startSrv = false;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (!apState.webServerActive) {
    apState.webServerActive = true;
    startSrv = true;
  }
  xSemaphoreGive(xStateMutex);
  if (startSrv) webServer.begin();

  if (!mdnsStarted) {
    if (MDNS.begin(MDNS_HOSTNAME)) {
      mdnsStarted = true;
      DBG_PRINTF("[mDNS] Aktif: http://%s.local (IP STA: %s)\n",
                 MDNS_HOSTNAME, WiFi.localIP().toString().c_str());
    }
    configTime((long)gmt * 3600L, 0, NTP_SERVER_1, NTP_SERVER_2);
  }

  if (!ntpSynced) {
    struct tm ti;
    if (getLocalTime(&ti, 15)) {
      ntpSynced = true;
      DBG_PRINTF("[NTP] Sinkron (UTC+%d): %02d:%02d:%02d\n",
                 gmt, ti.tm_hour, ti.tm_min, ti.tm_sec);
    }
  }
}

// ============================================================================
// FREERTOS TASK #1 (CORE 0): LOCAL WEB SERVER + DNS + SMART AP + WIFI STA
// ============================================================================
void localWebTask(void* param) {
  (void)param;
  initNetworkSubsystem();

  for (;;) {
    processNetCommands();

    bool apOn  = false;
    bool srvOn = false;
    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    apOn  = apState.apActive;
    srvOn = apState.webServerActive;
    xSemaphoreGive(xStateMutex);

    if (apOn)  dnsServer.processNextRequest();
    if (srvOn) webServer.handleClient();

    maintainHotspotAndWiFi();

    // Yield 5 ms agar Wi-Fi driver & IDLE Core 0 responsif (0 lag!)
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// ============================================================================
// FREERTOS TASK #2 (CORE 0): CLOUD HTTPS SYNC (TERPISAH & JEDA SAAT AP AKTIF!)
// ============================================================================
void cloudSyncTask(void* param) {
  (void)param;
  vTaskDelay(pdMS_TO_TICKS(4000)); // Tunggu boot awal stabil

  for (;;) {
    unsigned long now = millis();
    bool doSend = false;

    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    bool cloudOn     = cfg.cloudEnabled;
    bool apOn        = apState.apActive;
    uint16_t telSec  = cfg.telemetrySec;
    unsigned long nextTry = health.cloudNextTryMs;
    xSemaphoreGive(xStateMutex);

    if (gForceCloudNow) {
      gForceCloudNow = false;
      doSend = (WiFi.status() == WL_CONNECTED);
    } else if (cloudOn && !apOn && WiFi.status() == WL_CONNECTED) {
      // Jeda otomatis saat AP melayani HP agar Localhost 100% mulus!
      if ((now - lastTelemetryMs >= (unsigned long)telSec * 1000UL) &&
          ((long)(now - nextTry) >= 0)) {
        lastTelemetryMs = now;
        doSend = true;
      }
    }

    if (doSend) {
      sendTelemetryAndSyncConfig();
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

// ============================================================================
// PUSH BUTTON D14 (BERJALAN DI CORE 1, KIRIM PERINTAH AMAN KE CORE 0 VIA QUEUE)
// ============================================================================
void checkPushButton() {
  unsigned long now = millis();
  bool pressed = (digitalRead(PIN_BTN_LOCALHOST) == LOW);

  if (pressed) {
    if (btnPressStartMs == 0) {
      btnPressStartMs = now;
      btnLongHandled  = false;
    } else if (!btnLongHandled && (now - btnPressStartMs >= 5000UL)) {
      btnLongHandled = true;
      postNetCommand(NET_CMD_WIFI_RESET, "BTN_5S_RESET");
    }
  } else {
    if (btnPressStartMs != 0 && !btnLongHandled) {
      unsigned long held = now - btnPressStartMs;
      if (held >= 50UL && held < 4500UL) {
        bool apOn = false;
        xSemaphoreTake(xStateMutex, portMAX_DELAY);
        apOn = apState.apActive;
        xSemaphoreGive(xStateMutex);

        if (!apOn) postNetCommand(NET_CMD_AP_START, "PUSH_BTN_D14");
        else       postNetCommand(NET_CMD_AP_EXTEND, "PUSH_BTN_D14");
      }
    }
    btnPressStartMs = 0;
    btnLongHandled  = false;
  }
}

bool getCurrentMinutesOfDay(int& minutesOut) {
  if (!ntpSynced) return false;
  struct tm ti;
  if (!getLocalTime(&ti, 5)) return false;
  minutesOut = (ti.tm_hour * 60) + ti.tm_min;
  return true;
}
