/*
 * ============================================================================
 * MODUL 02 - DUAL-CORE NETWORK, SMART AP AUTO-RETURN KE AUTO & JAM OFFLINE (v5.0)
 * ============================================================================
 * Fitur Penting v5.0:
 *   1. Auto-Return ke MODE AUTO saat keluar / putus dari Localhost:
 *      - Begitu HP disconnect >5 detik dari Hotspot ATAU Localhost AP mati
 *        (timeout 60 dtk / tombol Matikan AP / CLI AP_OFF), sistem OTOMATIS
 *        mengembalikan mode ke AUTO, mereset seluruh tombol manual uji, dan
 *        mengembalikan 4 relay ke kondisi otomatis / jadwal semestinya!
 *   2. Jam Kandang Akurat Online (NTP) MAUPUN Offline (Auto-Sync dari Browser HP):
 *      - Saat HP membuka http://192.168.4.1, browser otomatis mengirim epoch UTC
 *        ke ESP32 -> settimeofday() sehingga jadwal Lampu 18:00-22:00 langsung
 *        berjalan tepat waktu bahkan tanpa internet!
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

// Kembalikan alat ke MODE AUTO & reset seluruh status uji manual seketika!
void revertToAutoMode(const char* reason) {
  bool wasManual = false;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (!cfg.autoMode) {
    wasManual = true;
    cfg.autoMode      = true;
    cfg.manualR1Mist  = false;
    cfg.manualR2Fan   = false;
    cfg.manualR3Water = false;
    cfg.manualR4Light = false;
    act.waterPumpStartMs = 0;
    act.mistStateStartMs = 0;
    act.mistInCooldown   = false;
    // Reset anti-chatter timestamp agar seluruh relay langsung kembali ke jadwal/otomatis!
    for (int i = 0; i < 4; i++) act.relayChangedMs[i] = 0;
    snprintf(act.lastNotice, sizeof(act.lastNotice), "Kembali ke AUTO (%s)", reason);
  }
  xSemaphoreGive(xStateMutex);

  if (wasManual) {
    gForceControlEval = true;
    gForceRelaySync   = true;
    DBG_PRINTF("[AUTO-RETURN] Keluar Localhost (%s) -> Mode kembali AUTO & relay dipulihkan!\n", reason);
  }
}

void setClockFromEpoch(int64_t epochUtc, const char* source) {
  if (epochUtc < 1700000000LL) return; // Tolak timestamp tak masuk akal (< tahun 2023)
  struct timeval tv;
  tv.tv_sec  = (time_t)epochUtc;
  tv.tv_usec = 0;
  settimeofday(&tv, NULL);

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  clk.synced = true;
  strncpy(clk.source, source, sizeof(clk.source) - 1);
  clk.source[sizeof(clk.source) - 1] = '\0';
  xSemaphoreGive(xStateMutex);

  gForceControlEval = true;
  gForceRelaySync   = true;

  char tbuf[12];
  int mins = 0;
  if (getLocalClockFormatted(tbuf, sizeof(tbuf), mins)) {
    DBG_PRINTF("[JAM] Tersinkron via %s -> Jam lokal: %s\n", source, tbuf);
  }
}

bool getLocalClockFormatted(char* outBuf, size_t outLen, int& minutesOut) {
  bool synced = false;
  int8_t gmt  = DEFAULT_GMT_OFFSET_HR;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  synced = clk.synced;
  gmt    = cfg.gmtOffsetHr;
  xSemaphoreGive(xStateMutex);

  if (!synced) {
    if (outBuf && outLen > 0) strncpy(outBuf, "--:--:--", outLen);
    return false;
  }

  time_t nowUtc = time(NULL);
  if (nowUtc < 1700000000L) {
    if (outBuf && outLen > 0) strncpy(outBuf, "--:--:--", outLen);
    return false;
  }

  time_t localTs = nowUtc + ((long)gmt * 3600L);
  struct tm ti;
  gmtime_r(&localTs, &ti);
  minutesOut = (ti.tm_hour * 60) + ti.tm_min;
  if (outBuf && outLen >= 9) {
    snprintf(outBuf, outLen, "%02d:%02d:%02d", ti.tm_hour, ti.tm_min, ti.tm_sec);
  }
  return true;
}

bool getCurrentMinutesOfDay(int& minutesOut) {
  return getLocalClockFormatted(NULL, 0, minutesOut);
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
  apState.apActive         = true;
  apState.apStartedMs      = now;
  apState.apDeadlineMs     = now + (durationSec * 1000UL);
  apState.apClients        = (uint8_t)WiFi.softAPgetStationNum();
  apState.hadClientSession = (apState.apClients > 0);
  apState.clientGoneMs     = 0;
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
    apState.apActive         = false;
    apState.apClients        = 0;
    apState.hadClientSession = false;
    apState.clientGoneMs     = 0;
    if (!hasSta && apState.webServerActive) {
      apState.webServerActive = false;
      stopSrv = true;
    }
  }
  xSemaphoreGive(xStateMutex);

  if (!wasActive) return;

  // WAJIB v5.0: Begitu Localhost dimatikan -> otomatis balik ke MODE AUTO & pulihkan relay!
  revertToAutoMode(reason);

  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  if (stopSrv) webServer.stop();

  if (hasSta) {
    WiFi.mode(WIFI_STA);
    DBG_PRINTF("[AP] Localhost OFF (%s) -> Mode WIFI_STA.\n", reason);
  } else {
    WiFi.mode(WIFI_OFF);
    DBG_PRINTF("[AP] Localhost OFF (%s) -> Mode WIFI_OFF (tekan D14 untuk ON).\n", reason);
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
    char ssidCopy[64], passCopy[64];

    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    apDur = cfg.apDurationSec;
    apNow = apState.apActive;
    strncpy(ssidCopy, cfg.staSsid, sizeof(ssidCopy) - 1); ssidCopy[sizeof(ssidCopy) - 1] = '\0';
    strncpy(passCopy, cfg.staPass, sizeof(passCopy) - 1); passCopy[sizeof(passCopy) - 1] = '\0';
    xSemaphoreGive(xStateMutex);

    switch (cmd.type) {
      case NET_CMD_AP_START:
        if (!apNow) startHotspot(cmd.reason, apDur);
        else        extendHotspot(apDur);
        break;
      case NET_CMD_AP_EXTEND:
        if (apNow) extendHotspot(apDur);
        else       startHotspot(cmd.reason, apDur);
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
        } else {
          WiFi.disconnect(true);
          if (!apNow) WiFi.mode(WIFI_OFF);
        }
        break;
      case NET_CMD_TZ_UPDATE:
        // Karena kita menghitung offset GMT secara eksplisit dari UTC, langsung trigger eval!
        gForceControlEval = true;
        gForceRelaySync   = true;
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

  bool doStopHard     = false;
  bool doStopIdle     = false;
  bool doClientRevert = false;
  bool hasSta         = false;
  char ssidCopy[64], passCopy[64];

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (apState.apActive) {
    uint8_t nCli = (uint8_t)WiFi.softAPgetStationNum();
    apState.apClients = nCli;

    // Deteksi HP disconnect dari Hotspot Localhost!
    if (nCli > 0) {
      apState.hadClientSession = true;
      apState.clientGoneMs     = 0;
    } else if (apState.hadClientSession) {
      if (apState.clientGoneMs == 0) {
        apState.clientGoneMs = now;
      } else if (now - apState.clientGoneMs >= AP_CLIENT_LOST_REVERT_MS) {
        apState.hadClientSession = false;
        apState.clientGoneMs     = 0;
        if (!cfg.autoMode) doClientRevert = true;
      }
    }

    unsigned long sessionElapsed = now - apState.apStartedMs;
    if (sessionElapsed >= (AP_MAX_HARD_CAP_SEC * 1000UL)) {
      doStopHard = true;
    } else if ((long)(now - apState.apDeadlineMs) >= 0) {
      doStopIdle = true;
    }
  }
  hasSta = (strlen(cfg.staSsid) > 0);
  strncpy(ssidCopy, cfg.staSsid, sizeof(ssidCopy) - 1); ssidCopy[sizeof(ssidCopy) - 1] = '\0';
  strncpy(passCopy, cfg.staPass, sizeof(passCopy) - 1); passCopy[sizeof(passCopy) - 1] = '\0';
  xSemaphoreGive(xStateMutex);

  if (doClientRevert)  revertToAutoMode("HP_DISCONNECT");
  if (doStopHard)      stopHotspot("HARD_CAP_15M");
  else if (doStopIdle) stopHotspot("SMART_IDLE_OFF");

  if (!hasSta) return;

  if (WiFi.status() != WL_CONNECTED) {
    if (now - lastWifiRetryMs >= WIFI_RETRY_INTERVAL_MS) {
      lastWifiRetryMs = now;
      if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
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
    // Sinkron UTC murni via NTP (offset GMT diterapkan dinamis di getLocalClockFormatted)
    configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);
  }

  bool needNtp = false;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  needNtp = (!clk.synced || strcmp(clk.source, "NTP") != 0);
  xSemaphoreGive(xStateMutex);

  if (needNtp) {
    time_t nowUtc = time(NULL);
    if (nowUtc >= 1700000000L) {
      // Pastikan ini benar dari NTP (configTime baru menyetel UTC jika belum disetel HP, atau cek berkala)
      struct tm ti;
      if (getLocalTime(&ti, 10)) {
        xSemaphoreTake(xStateMutex, portMAX_DELAY);
        if (!clk.synced) {
          clk.synced = true;
          strncpy(clk.source, "NTP", sizeof(clk.source) - 1);
        }
        xSemaphoreGive(xStateMutex);
      }
    }
  }
}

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
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void cloudSyncTask(void* param) {
  (void)param;
  vTaskDelay(pdMS_TO_TICKS(4000));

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
      if ((now - lastTelemetryMs >= (unsigned long)telSec * 1000UL) &&
          ((long)(now - nextTry) >= 0)) {
        lastTelemetryMs = now;
        doSend = true;
      }
    }

    if (doSend) sendTelemetryAndSyncConfig();
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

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
