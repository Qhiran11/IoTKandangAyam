/*
 * ============================================================================
 * MODUL 08 - LOCAL WEB SERVER CORE 0 (v5.0: TUKAR RELAY 1-KLIK & SYNC JAM HP)
 * ============================================================================
 * Endpoints:
 *   - GET  /               : Dashboard HP 4-Tab (PROGMEM)
 *   - GET  /favicon.ico    : 204 No Content
 *   - GET  /api/live       : JSON ringan (~750 B) dari snapshot RAM
 *   - GET  /api/config     : JSON 48 variabel dinamis
 *   - GET  /api/status     : JSON lengkap (live + config)
 *   - POST /api/control    : AUTO/MANUAL (snapshot mulus!) + manual relays + reset fault
 *   - POST /api/swap-relay : Tukar real-time 2 fungsi relay (mis. lamp <-> water)
 *   - POST /api/time       : Sinkronisasi jam RTC ESP32 dari browser HP (offline!)
 *   - POST /api/settings   : Simpan seluruh 48 variabel (NVS "banuamanu50")
 *   - POST /api/ap         : extend / ping / off (off otomatis balik ke AUTO!)
 *   - POST /api/factory-reset : Pulihkan default pabrik (Wi-Fi/API Key aman)
 * ============================================================================
 */

void registerWebRoutes() {
  webServer.on("/",                  HTTP_GET,  handleHttpRoot);
  webServer.on("/favicon.ico",       HTTP_GET,  []() { webServer.send(204); });
  webServer.on("/api/live",          HTTP_GET,  handleHttpLive);
  webServer.on("/api/config",        HTTP_GET,  handleHttpConfigGet);
  webServer.on("/api/status",        HTTP_GET,  handleHttpStatus);
  webServer.on("/api/control",       HTTP_POST, handleHttpControl);
  webServer.on("/api/swap-relay",    HTTP_POST, handleHttpSwapRelay);
  webServer.on("/api/time",          HTTP_POST, handleHttpTimeSync);
  webServer.on("/api/settings",      HTTP_POST, handleHttpSettings);
  webServer.on("/api/ap",            HTTP_POST, handleHttpApAction);
  webServer.on("/api/factory-reset", HTTP_POST, handleHttpFactoryReset);

  webServer.onNotFound([]() {
    bool apOn = false;
    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    apOn = apState.apActive;
    xSemaphoreGive(xStateMutex);

    if (apOn) {
      webServer.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
      webServer.send(302, "text/plain", "");
    } else {
      webServer.send(404, "text/plain", "Not Found");
    }
  });
}

void handleHttpRoot() {
  touchSmartHotspot("PAGE_LOAD");
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send_P(200, "text/html", INDEX_HTML);
}

void handleHttpLive() {
  if (webServer.hasArg("active") && webServer.arg("active") == "1") {
    touchSmartHotspot("USER_REFRESH");
  }
  SystemSnapshot snap;
  captureSnapshot(snap);
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", buildLiveJsonFromSnapshot(snap, false));
}

void handleHttpConfigGet() {
  touchSmartHotspot("LOAD_CONFIG");
  SystemSnapshot snap;
  captureSnapshot(snap);
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", buildConfigOnlyJsonFromSnapshot(snap));
}

void handleHttpStatus() {
  SystemSnapshot snap;
  captureSnapshot(snap);
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", buildLiveJsonFromSnapshot(snap, true));
}

void handleHttpTimeSync() {
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"ok\":false}");
    return;
  }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<256> doc;
#endif
  if (deserializeJson(doc, webServer.arg("plain"))) {
    webServer.send(400, "application/json", "{\"ok\":false}");
    return;
  }
  int64_t epochUtc = doc["epoch"] | 0LL;
  if (epochUtc >= 1700000000LL) {
    setClockFromEpoch(epochUtc, "HP_BROWSER");
    char tbuf[12] = "--:--:--";
    int mins = 0;
    getLocalClockFormatted(tbuf, sizeof(tbuf), mins);
    String resp = String("{\"ok\":true,\"time_str\":\"") + tbuf + "\"}";
    webServer.send(200, "application/json", resp);
  } else {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"epoch tidak valid\"}");
  }
}

void handleHttpControl() {
  touchSmartHotspot("CONTROL_POST");
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"body kosong\"}");
    return;
  }

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<512> doc;
#endif
  if (deserializeJson(doc, webServer.arg("plain"))) {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"JSON tidak valid\"}");
    return;
  }

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  act.lastNotice[0] = '\0';

  if (!doc["mode"].isNull()) {
    bool newAuto = (String((const char*)doc["mode"]) == "AUTO");
    if (newAuto != cfg.autoMode) {
      cfg.autoMode = newAuto;
      if (!cfg.autoMode) {
        // FIX v5.0: Snapshot kondisi relay aktual saat masuk MANUAL agar relay lain tidak loncat!
        cfg.manualR1Mist  = act.r1Mist;
        cfg.manualR2Fan   = act.r2Fan;
        cfg.manualR3Water = act.r3Water;
        cfg.manualR4Light = act.r4Light;
        act.manualActivityMs = millis();
      } else {
        cfg.manualR1Mist  = false;
        cfg.manualR2Fan   = false;
        cfg.manualR3Water = false;
        cfg.manualR4Light = false;
        for (int i = 0; i < 4; i++) act.relayChangedMs[i] = 0;
      }
    }
  }

  bool manualTouched = false;
  if (!doc["r1_misting"].isNull())    { cfg.manualR1Mist  = doc["r1_misting"].as<bool>();    manualTouched = true; }
  if (!doc["r2_fan"].isNull())        { cfg.manualR2Fan   = doc["r2_fan"].as<bool>();        manualTouched = true; }
  if (!doc["r3_water_pump"].isNull()) { cfg.manualR3Water = doc["r3_water_pump"].as<bool>(); manualTouched = true; }
  if (!doc["r4_light"].isNull())      { cfg.manualR4Light = doc["r4_light"].as<bool>();      manualTouched = true; }

  if (manualTouched && !cfg.autoMode) {
    act.manualActivityMs = millis();
    // Terapkan langsung pada act agar respons JSON langsung mencerminkan kondisi terbaru!
    act.r1Mist  = cfg.manualR1Mist;
    act.r2Fan   = cfg.manualR2Fan;
    act.r3Water = cfg.manualR3Water;
    act.r4Light = cfg.manualR4Light;
    if (cfg.pumpInterlock && act.r1Mist && act.r3Water) {
      // Jika baru saja menyalakan R1 (mist) matikan R3, atau jika baru nyalakan R3 matikan R1
      if (!doc["r1_misting"].isNull() && doc["r1_misting"].as<bool>()) {
        act.r3Water = false; cfg.manualR3Water = false;
        strncpy(act.lastNotice, "Interlock aktif: Pompa Air dimatikan karena Embun ON", sizeof(act.lastNotice) - 1);
      } else {
        act.r1Mist = false; cfg.manualR1Mist = false;
        strncpy(act.lastNotice, "Interlock aktif: Embun dimatikan karena Pompa Air ON", sizeof(act.lastNotice) - 1);
      }
    }
  }

  if (doc["reset_water_fault"] | false) {
    act.waterPumpFault      = false;
    act.waterFaultReason[0] = '\0';
    act.pumpCyclesThisHour  = 0;
  }
  if (doc["clear_reset_alert"] | false) {
    health.faultMask &= (uint16_t)(~FAULT_RESET_ABNORMAL);
  }
  xSemaphoreGive(xStateMutex);

  gForceControlEval = true;
  gForceRelaySync   = true;

  SystemSnapshot snap;
  captureSnapshot(snap);
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", buildLiveJsonFromSnapshot(snap, false));
}

// FITUR BARU v5.0: Tukar 2 Fungsi Relay secara Real-Time 1-Klik!
// Payload: {"a":"light","b":"water"} (opsi: "mist","fan","water","light")
void handleHttpSwapRelay() {
  touchSmartHotspot("SWAP_RELAY");
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"body kosong\"}");
    return;
  }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<256> doc;
#endif
  if (deserializeJson(doc, webServer.arg("plain"))) {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"JSON tidak valid\"}");
    return;
  }

  String fa = doc["a"] | "";
  String fb = doc["b"] | "";
  if (fa.length() == 0 || fb.length() == 0 || fa == fb) {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"Pilih 2 fungsi relay yang berbeda!\"}");
    return;
  }

  auto getPtr = [](CoopConfig& c, const String& k) -> uint8_t* {
    if (k == "mist")  return &c.chMist;
    if (k == "fan")   return &c.chFan;
    if (k == "water") return &c.chWater;
    if (k == "light") return &c.chLight;
    return nullptr;
  };

  bool ok = false;
  uint8_t newA = 0, newB = 0;
  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  uint8_t* pa = getPtr(cfg, fa);
  uint8_t* pb = getPtr(cfg, fb);
  if (pa && pb) {
    uint8_t tmp = *pa;
    *pa = *pb;
    *pb = tmp;
    newA = *pa;
    newB = *pb;
    ok = true;
    snprintf(act.lastNotice, sizeof(act.lastNotice), "Relay ditukar: %s=R%u, %s=R%u",
             fa.c_str(), newA, fb.c_str(), newB);
  }
  xSemaphoreGive(xStateMutex);

  if (!ok) {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"Nama fungsi tidak valid\"}");
    return;
  }

  saveConfig();
  gForceControlEval = true;
  gForceRelaySync   = true;

  char resp[128];
  snprintf(resp, sizeof(resp), "{\"ok\":true,\"a\":\"%s\",\"ch_a\":%u,\"b\":\"%s\",\"ch_b\":%u}",
           fa.c_str(), newA, fb.c_str(), newB);
  webServer.send(200, "application/json", resp);
}

void handleHttpSettings() {
  touchSmartHotspot("SETTINGS_SAVE");
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"body kosong\"}");
    return;
  }

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<3584> doc;
#endif
  if (deserializeJson(doc, webServer.arg("plain"))) {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"JSON tidak valid\"}");
    return;
  }

  bool wifiChanged  = false;
  bool tzChanged    = false;
  bool cloudChanged = false;
  bool wasAdjusted  = false;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);

  // Grup 1 (10)
  if (!doc["tank_full_cm"].isNull())       cfg.tankFullCm       = doc["tank_full_cm"].as<float>();
  if (!doc["tank_empty_cm"].isNull())      cfg.tankEmptyCm      = doc["tank_empty_cm"].as<float>();
  if (!doc["us_min_valid_cm"].isNull())    cfg.usMinValidCm     = doc["us_min_valid_cm"].as<float>();
  if (!doc["water_low_pct"].isNull())      cfg.waterLowPct      = doc["water_low_pct"].as<float>();
  if (!doc["water_high_pct"].isNull())     cfg.waterHighPct     = doc["water_high_pct"].as<float>();
  if (!doc["pump_max_run_sec"].isNull())   cfg.pumpMaxRunSec    = doc["pump_max_run_sec"].as<uint16_t>();
  if (!doc["pump_dryrun_sec"].isNull())    cfg.pumpDryRunSec    = doc["pump_dryrun_sec"].as<uint16_t>();
  if (!doc["pump_max_per_hr"].isNull())    cfg.pumpMaxPerHour   = doc["pump_max_per_hr"].as<uint8_t>();
  if (!doc["use_float_switch"].isNull())   cfg.useFloatSwitch   = doc["use_float_switch"].as<bool>();
  if (!doc["us_enabled"].isNull())         cfg.usEnabled        = doc["us_enabled"].as<bool>();

  // Grup 2 (6)
  if (!doc["fan_temp_on"].isNull())        cfg.fanTempOn        = doc["fan_temp_on"].as<float>();
  if (!doc["fan_temp_off"].isNull())       cfg.fanTempOff       = doc["fan_temp_off"].as<float>();
  if (!doc["fan_thi_on"].isNull())         cfg.fanThiOn         = doc["fan_thi_on"].as<float>();
  if (!doc["fan_thi_off"].isNull())        cfg.fanThiOff        = doc["fan_thi_off"].as<float>();
  if (!doc["fan_rh_on"].isNull())          cfg.fanRhOn          = doc["fan_rh_on"].as<float>();
  if (!doc["fan_rh_off"].isNull())         cfg.fanRhOff         = doc["fan_rh_off"].as<float>();

  // Grup 3 (5)
  if (!doc["mist_temp_on"].isNull())       cfg.mistTempOn       = doc["mist_temp_on"].as<float>();
  if (!doc["mist_temp_off"].isNull())      cfg.mistTempOff      = doc["mist_temp_off"].as<float>();
  if (!doc["mist_max_rh"].isNull())        cfg.mistMaxRh        = doc["mist_max_rh"].as<float>();
  if (!doc["mist_on_sec"].isNull())        cfg.mistOnSec        = doc["mist_on_sec"].as<uint16_t>();
  if (!doc["mist_cooldown_sec"].isNull())  cfg.mistCooldownS    = doc["mist_cooldown_sec"].as<uint16_t>();

  // Grup 4 (5)
  if (!doc["dht_temp_offset"].isNull())    cfg.dhtTempOffset    = doc["dht_temp_offset"].as<float>();
  if (!doc["dht_hum_offset"].isNull())     cfg.dhtHumOffset     = doc["dht_hum_offset"].as<float>();
  if (!doc["dht4_inside_coop"].isNull())   cfg.dht4InsideCoop   = doc["dht4_inside_coop"].as<bool>();
  if (!doc["ds18_in_coop_avg"].isNull())   cfg.ds18InCoopAvg    = doc["ds18_in_coop_avg"].as<bool>();
  if (!doc["water_temp_warn_c"].isNull())  cfg.waterTempWarnC   = doc["water_temp_warn_c"].as<float>();

  // Grup 5 (4): Lampu Berbasis Waktu (18:00 - 22:00)
  if (!doc["light_enabled"].isNull())      cfg.lightEnabled     = doc["light_enabled"].as<bool>();
  if (!doc["light_start_min"].isNull())    cfg.lightStartMin    = doc["light_start_min"].as<uint16_t>();
  if (!doc["light_end_min"].isNull())      cfg.lightEndMin      = doc["light_end_min"].as<uint16_t>();
  if (!doc["gmt_offset_hr"].isNull()) {
    int8_t newGmt = (int8_t)doc["gmt_offset_hr"].as<int>();
    if (newGmt != cfg.gmtOffsetHr) {
      cfg.gmtOffsetHr = newGmt;
      tzChanged = true;
    }
  }

  // Grup 6 (9): Relay Mapping, Polaritas Invert & Interlock
  if (!doc["ch_mist"].isNull())            cfg.chMist           = doc["ch_mist"].as<uint8_t>();
  if (!doc["ch_fan"].isNull())             cfg.chFan            = doc["ch_fan"].as<uint8_t>();
  if (!doc["ch_water"].isNull())           cfg.chWater          = doc["ch_water"].as<uint8_t>();
  if (!doc["ch_light"].isNull())           cfg.chLight          = doc["ch_light"].as<uint8_t>();
  if (!doc["inv_r1"].isNull())             cfg.invR1            = doc["inv_r1"].as<bool>();
  if (!doc["inv_r2"].isNull())             cfg.invR2            = doc["inv_r2"].as<bool>();
  if (!doc["inv_r3"].isNull())             cfg.invR3            = doc["inv_r3"].as<bool>();
  if (!doc["inv_r4"].isNull())             cfg.invR4            = doc["inv_r4"].as<bool>();
  if (!doc["pump_interlock"].isNull())     cfg.pumpInterlock    = doc["pump_interlock"].as<bool>();

  // Grup 7 (9): Sistem, Smart AP & Cloud
  if (!doc["manual_timeout_min"].isNull()) cfg.manualTimeoutMin = doc["manual_timeout_min"].as<uint16_t>();
  if (!doc["ap_duration_sec"].isNull())    cfg.apDurationSec    = doc["ap_duration_sec"].as<uint16_t>();
  if (!doc["telemetry_sec"].isNull())      cfg.telemetrySec     = doc["telemetry_sec"].as<uint16_t>();
  if (!doc["cloud_enabled"].isNull()) {
    bool newCloud = doc["cloud_enabled"].as<bool>();
    if (newCloud != cfg.cloudEnabled) {
      cfg.cloudEnabled = newCloud;
      cloudChanged = true;
    }
  }
  if (!doc["api_url"].isNull()) {
    String u = doc["api_url"].as<String>();
    u.trim();
    if (u.length() >= 10 && strcmp(u.c_str(), cfg.apiUrl) != 0) {
      strncpy(cfg.apiUrl, u.c_str(), sizeof(cfg.apiUrl) - 1);
      cfg.apiUrl[sizeof(cfg.apiUrl) - 1] = '\0';
      cloudChanged = true;
    }
  }
  if (!doc["device_id"].isNull()) {
    String id = doc["device_id"].as<String>();
    id.trim();
    if (id.length() > 0) {
      strncpy(cfg.deviceId, id.c_str(), sizeof(cfg.deviceId) - 1);
      cfg.deviceId[sizeof(cfg.deviceId) - 1] = '\0';
      cloudChanged = true;
    }
  }
  if (!doc["api_key"].isNull()) {
    String key = doc["api_key"].as<String>();
    key.trim();
    if (key.length() > 0) {
      strncpy(cfg.apiKey, key.c_str(), sizeof(cfg.apiKey) - 1);
      cfg.apiKey[sizeof(cfg.apiKey) - 1] = '\0';
      cloudChanged = true;
    }
  }
  if (!doc["sta_ssid"].isNull()) {
    String s = doc["sta_ssid"].as<String>();
    s.trim();
    if (strcmp(s.c_str(), cfg.staSsid) != 0) {
      strncpy(cfg.staSsid, s.c_str(), sizeof(cfg.staSsid) - 1);
      cfg.staSsid[sizeof(cfg.staSsid) - 1] = '\0';
      if (s.length() == 0) cfg.staPass[0] = '\0';
      wifiChanged = true;
    }
  }
  if (!doc["sta_pass"].isNull()) {
    String p = doc["sta_pass"].as<String>();
    if (p.length() > 0 && strcmp(p.c_str(), cfg.staPass) != 0) {
      strncpy(cfg.staPass, p.c_str(), sizeof(cfg.staPass) - 1);
      cfg.staPass[sizeof(cfg.staPass) - 1] = '\0';
      wifiChanged = true;
    }
  }

  wasAdjusted = sanitizeConfigStruct(cfg);
  if (cloudChanged) {
    health.cloudFailStreak = 0;
    health.cloudNextTryMs  = 0;
  }
  xSemaphoreGive(xStateMutex);

  saveConfig();
  gForceControlEval = true;
  gForceRelaySync   = true;
  if (tzChanged)   postNetCommand(NET_CMD_TZ_UPDATE, "WEB_TZ");
  if (wifiChanged) postNetCommand(NET_CMD_WIFI_RECONNECT, "WEB_WIFI");

  String resp = String("{\"ok\":true,\"adjusted\":") + (wasAdjusted ? "true" : "false") + "}";
  webServer.send(200, "application/json", resp);
}

void handleHttpApAction() {
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"ok\":false}");
    return;
  }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<256> doc;
#endif
  if (deserializeJson(doc, webServer.arg("plain"))) {
    webServer.send(400, "application/json", "{\"ok\":false}");
    return;
  }

  String action = doc["action"] | "";
  if (action == "extend" || action == "ping") {
    touchSmartHotspot(action == "ping" ? "SMART_ACTIVITY" : "USER_EXTEND");
    String resp = String("{\"ok\":true,\"ap_remaining_sec\":") + getHotspotRemainingSec() + "}";
    webServer.send(200, "application/json", resp);
  } else if (action == "off") {
    webServer.send(200, "application/json", "{\"ok\":true,\"ap_active\":false,\"mode\":\"AUTO\"}");
    postNetCommand(NET_CMD_AP_STOP, "WEB_USER_OFF");
  } else {
    webServer.send(400, "application/json", "{\"ok\":false,\"err\":\"aksi tidak dikenal\"}");
  }
}

void handleHttpFactoryReset() {
  touchSmartHotspot("FACTORY_RESET");
  applyFactoryDefaults();
  gForceControlEval = true;
  gForceRelaySync   = true;
  webServer.send(200, "application/json",
                 "{\"ok\":true,\"msg\":\"48 variabel dikembalikan ke default pabrik (Wi-Fi & API Key tetap aman).\"}");
}
