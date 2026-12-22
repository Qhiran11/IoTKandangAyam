/*
 * ============================================================================
 * MODUL 08 - LOCAL WEB SERVER CORE 0 (SMART TIMER + ENDPOINT RINGAN v4.1)
 * ============================================================================
 * Berjalan penuh di Core 0 (LocalWebTask):
 *   - GET  /              : UI Mobile PROGMEM (otomatis reset Smart Timer 60s)
 *   - GET  /favicon.ico   : 204 No Content (cegah spam redirect browser HP)
 *   - GET  /api/live      : JSON super ringan ~750 B dari snapshot RAM (< 2ms!)
 *                           (?active=1 mereset Smart Timer saat aksi manual)
 *   - GET  /api/config    : JSON 42 variabel dinamis (diambil 1x saja!)
 *   - GET  /api/status    : JSON lengkap kompatibel mundur (live + config)
 *   - POST /api/control   : Mode AUTO/MANUAL, manual relay, reset fault
 *   - POST /api/settings  : Simpan seluruh 42 variabel + Relay Channel Map
 *   - POST /api/ap        : {"action":"extend"|"ping"|"off"} Smart AP
 *   - POST /api/factory-reset : Pulihkan ambang pabrik (Wi-Fi/API Key aman)
 * ============================================================================
 */

void registerWebRoutes() {
  webServer.on("/",                  HTTP_GET,  handleHttpRoot);
  webServer.on("/favicon.ico",       HTTP_GET,  []() { webServer.send(204); });
  webServer.on("/api/live",          HTTP_GET,  handleHttpLive);
  webServer.on("/api/config",        HTTP_GET,  handleHttpConfigGet);
  webServer.on("/api/status",        HTTP_GET,  handleHttpStatus);
  webServer.on("/api/control",       HTTP_POST, handleHttpControl);
  webServer.on("/api/settings",      HTTP_POST, handleHttpSettings);
  webServer.on("/api/ap",            HTTP_POST, handleHttpApAction);
  webServer.on("/api/factory-reset", HTTP_POST, handleHttpFactoryReset);

  // Captive portal redirect otomatis ke http://192.168.4.1/ saat AP aktif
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
  // Polling otomatis pasif TIDAK mereset timer agar AP mati jika HP ditaruh;
  // aksi aktif pengguna (?active=1, klik refresh/hold) mereset Smart Timer 60 dtk!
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

  bool modeChanged   = false;
  bool manualTouched = false;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (!doc["mode"].isNull()) {
    bool newAuto = (String((const char*)doc["mode"]) == "AUTO");
    if (newAuto != cfg.autoMode) {
      cfg.autoMode = newAuto;
      modeChanged  = true;
    }
    if (!cfg.autoMode) {
      act.manualActivityMs = millis();
    }
  }

  if (!doc["r1_misting"].isNull())    { cfg.manualR1Mist  = doc["r1_misting"].as<bool>();    manualTouched = true; }
  if (!doc["r2_fan"].isNull())        { cfg.manualR2Fan   = doc["r2_fan"].as<bool>();        manualTouched = true; }
  if (!doc["r3_water_pump"].isNull()) { cfg.manualR3Water = doc["r3_water_pump"].as<bool>(); manualTouched = true; }
  if (!doc["r4_light"].isNull())      { cfg.manualR4Light = doc["r4_light"].as<bool>();      manualTouched = true; }
  if (manualTouched) {
    act.manualActivityMs = millis();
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

  if (modeChanged) saveConfig();

  // Minta Core 1 segera mengevaluasi ulang & kirim relay
  gForceControlEval = true;
  gForceRelaySync   = true;

  webServer.send(200, "application/json", "{\"ok\":true}");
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

  // Mode & Manual Fallback
  if (!doc["manual_timeout_min"].isNull()) cfg.manualTimeoutMin = doc["manual_timeout_min"].as<uint16_t>();

  // Grup 1: Tangki Air Minum & Ultrasonik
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

  // Grup 2: Kontrol Kipas Exhaust (R2)
  if (!doc["fan_temp_on"].isNull())        cfg.fanTempOn        = doc["fan_temp_on"].as<float>();
  if (!doc["fan_temp_off"].isNull())       cfg.fanTempOff       = doc["fan_temp_off"].as<float>();
  if (!doc["fan_thi_on"].isNull())         cfg.fanThiOn         = doc["fan_thi_on"].as<float>();
  if (!doc["fan_thi_off"].isNull())        cfg.fanThiOff        = doc["fan_thi_off"].as<float>();
  if (!doc["fan_rh_on"].isNull())          cfg.fanRhOn          = doc["fan_rh_on"].as<float>();
  if (!doc["fan_rh_off"].isNull())         cfg.fanRhOff         = doc["fan_rh_off"].as<float>();

  // Grup 3: Kontrol Misting / Embun (R1)
  if (!doc["mist_temp_on"].isNull())       cfg.mistTempOn       = doc["mist_temp_on"].as<float>();
  if (!doc["mist_temp_off"].isNull())      cfg.mistTempOff      = doc["mist_temp_off"].as<float>();
  if (!doc["mist_max_rh"].isNull())        cfg.mistMaxRh        = doc["mist_max_rh"].as<float>();
  if (!doc["mist_on_sec"].isNull())        cfg.mistOnSec        = doc["mist_on_sec"].as<uint16_t>();
  if (!doc["mist_cooldown_sec"].isNull())  cfg.mistCooldownS    = doc["mist_cooldown_sec"].as<uint16_t>();

  // Grup 4: Sensor Gas MQ (D32)
  if (!doc["gas_enabled"].isNull())        cfg.gasEnabled       = doc["gas_enabled"].as<bool>();
  if (!doc["gas_safe_adc"].isNull())       cfg.gasSafeAdc       = doc["gas_safe_adc"].as<int>();
  if (!doc["gas_warn_adc"].isNull())       cfg.gasWarnAdc       = doc["gas_warn_adc"].as<int>();
  if (!doc["gas_danger_adc"].isNull())     cfg.gasDangerAdc     = doc["gas_danger_adc"].as<int>();

  // Grup 5: Kalibrasi Offset & Peran Sensor Suhu
  if (!doc["dht_temp_offset"].isNull())    cfg.dhtTempOffset    = doc["dht_temp_offset"].as<float>();
  if (!doc["dht_hum_offset"].isNull())     cfg.dhtHumOffset     = doc["dht_hum_offset"].as<float>();
  if (!doc["dht4_inside_coop"].isNull())   cfg.dht4InsideCoop   = doc["dht4_inside_coop"].as<bool>();
  if (!doc["ds18_in_coop_avg"].isNull())   cfg.ds18InCoopAvg    = doc["ds18_in_coop_avg"].as<bool>();
  if (!doc["water_temp_warn_c"].isNull())  cfg.waterTempWarnC   = doc["water_temp_warn_c"].as<float>();

  // Grup 6: Jadwal Lampu Fotoperiod & Zona Waktu
  if (!doc["light_enabled"].isNull())      cfg.lightEnabled     = doc["light_enabled"].as<bool>();
  if (!doc["light_morn_start"].isNull())   cfg.lightMornStart   = doc["light_morn_start"].as<uint16_t>();
  if (!doc["light_morn_end"].isNull())     cfg.lightMornEnd     = doc["light_morn_end"].as<uint16_t>();
  if (!doc["light_eve_start"].isNull())    cfg.lightEveStart    = doc["light_eve_start"].as<uint16_t>();
  if (!doc["light_eve_end"].isNull())      cfg.lightEveEnd      = doc["light_eve_end"].as<uint16_t>();
  if (!doc["gmt_offset_hr"].isNull()) {
    int8_t newGmt = (int8_t)doc["gmt_offset_hr"].as<int>();
    if (newGmt != cfg.gmtOffsetHr) {
      cfg.gmtOffsetHr = newGmt;
      tzChanged = true;
    }
  }

  // Grup 7: Flexible Relay Channel Mapping (1..4, validasi permutasi unik!)
  if (!doc["ch_mist"].isNull())  cfg.chMist  = doc["ch_mist"].as<uint8_t>();
  if (!doc["ch_fan"].isNull())   cfg.chFan   = doc["ch_fan"].as<uint8_t>();
  if (!doc["ch_water"].isNull()) cfg.chWater = doc["ch_water"].as<uint8_t>();
  if (!doc["ch_light"].isNull()) cfg.chLight = doc["ch_light"].as<uint8_t>();

  // Grup 8: Durasi Smart AP, Jaringan STA & Website API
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

  // Terapkan langsung ke Core 1 dan antrekan perubahan jaringan setelah HTTP 200 terkirim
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
    webServer.send(200, "application/json", "{\"ok\":true,\"ap_active\":false}");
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
                 "{\"ok\":true,\"msg\":\"Default pabrik dipulihkan (Wi-Fi & API Key tetap aman).\"}");
}
