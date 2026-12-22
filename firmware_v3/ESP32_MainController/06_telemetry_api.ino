/*
 * ============================================================================
 * MODUL 06 - BUILDER JSON TELEMETRI & KOMUNIKASI HTTPS KE BANUAMANU.ID (v3.0)
 * ============================================================================
 */

String buildTelemetryJson(bool includeLocalConfig) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<2048> doc;
#endif

  doc["device_id"]        = cfg.deviceId;
  doc["firmware_version"] = FIRMWARE_VERSION;
  doc["sensor_profile"]   = "4xDHT22_1xDS18B20";
  doc["uptime_sec"]       = millis() / 1000UL;
  doc["wifi_rssi"]        = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
  doc["mode"]             = cfg.autoMode ? "AUTO" : "MANUAL";
  doc["arduino_online"]   = act.arduinoOnline;

  // 4x Sensor DHT (Suhu + Kelembapan)
  const char* zoneNames[4] = {"zone1_left", "zone2_mid", "zone3_right", "zone4_top_or_out"};
  JsonArray zones = CREATE_JSON_ARR(doc, "dht_zones");
  for (int i = 0; i < 4; i++) {
    JsonObject z = ADD_JSON_OBJ(zones);
    z["zone"] = zoneNames[i];
    z["pin"]  = DHT_PINS[i];
    z["ok"]   = data.dhtZones[i].ok;
    if (data.dhtZones[i].ok) {
      z["temp_c"]       = roundf(data.dhtZones[i].temp * 10.0f) / 10.0f;
      z["humidity_pct"] = roundf(data.dhtZones[i].hum * 10.0f) / 10.0f;
    } else {
      z["temp_c"]       = nullptr;
      z["humidity_pct"] = nullptr;
    }
  }

  // 1x Sensor Suhu Waterproof DS18B20
  JsonObject dsObj = CREATE_JSON_OBJ(doc, "waterproof_probe");
  dsObj["role"] = DS18_INCLUDE_IN_COOP_AVG ? "coop_wet_zone" : "drinking_water";
  dsObj["pin"]  = PIN_DS18_WATERPROOF;
  dsObj["ok"]   = data.dsOk;
  if (data.dsOk) dsObj["temp_c"] = roundf(data.dsTemp * 100.0f) / 100.0f;
  else           dsObj["temp_c"] = nullptr;

  // Ringkasan Iklim & THI
  JsonObject clim = CREATE_JSON_OBJ(doc, "climate");
  if (!isnan(data.tempCoopAvg)) clim["coop_avg_temp_c"] = roundf(data.tempCoopAvg * 10.0f) / 10.0f;
  else                          clim["coop_avg_temp_c"] = nullptr;
  if (!isnan(data.tempCoopMax)) clim["coop_max_temp_c"] = roundf(data.tempCoopMax * 10.0f) / 10.0f;
  else                          clim["coop_max_temp_c"] = nullptr;
  clim["temp_gradient_c"] = roundf(data.tempDelta * 10.0f) / 10.0f;
  if (data.anyHumOk) {
    clim["coop_avg_humidity_pct"] = roundf(data.humCoopAvg * 10.0f) / 10.0f;
    clim["coop_max_humidity_pct"] = roundf(data.humCoopMax * 10.0f) / 10.0f;
  } else {
    clim["coop_avg_humidity_pct"] = nullptr;
    clim["coop_max_humidity_pct"] = nullptr;
  }
  if (!isnan(data.thi)) clim["thi"] = roundf(data.thi * 10.0f) / 10.0f;
  else                  clim["thi"] = nullptr;
  clim["thermal_status"] = data.thermalStatus;

  // Gas MQ
  JsonObject gas = CREATE_JSON_OBJ(doc, "gas");
  gas["adc_raw"]    = data.gasAdcRaw;
  gas["adc_ema"]    = (int)roundf(data.gasAdcEma);
  gas["voltage_v"]  = roundf(data.gasVoltage * 100.0f) / 100.0f;
  gas["preheating"] = data.gasPreheating;
  gas["status"]     = data.gasStatus;

  // Tangki Air Minum
  JsonObject water = CREATE_JSON_OBJ(doc, "water");
  if (data.waterSensorOk) {
    water["distance_cm"] = roundf(data.waterDistCm * 10.0f) / 10.0f;
    water["level_pct"]   = roundf(data.waterPct * 10.0f) / 10.0f;
  } else {
    water["distance_cm"] = nullptr;
    water["level_pct"]   = nullptr;
  }
  water["float_full"]   = data.floatSwitchFull;
  water["pump_fault"]   = act.waterPumpFault;
  water["fault_reason"] = act.waterFaultReason;

  // Status 4 Aktuator
  JsonObject relays = CREATE_JSON_OBJ(doc, "relays");
  relays["r1_misting"]    = act.r1Mist;
  relays["r2_fan"]        = act.r2Fan;
  relays["r3_water_pump"] = act.r3Water;
  relays["r4_light"]      = act.r4Light;

  if (includeLocalConfig) {
    JsonObject net = CREATE_JSON_OBJ(doc, "network");
    net["ap_active"]        = apState.apActive;
    net["ap_ssid"]          = LOCAL_AP_SSID;
    net["ap_ip"]            = apState.apActive ? WiFi.softAPIP().toString() : "";
    net["ap_remaining_sec"] = getHotspotRemainingSec();
    net["ap_clients"]       = apState.apActive ? WiFi.softAPgetStationNum() : 0;
    net["sta_ssid"]         = cfg.staSsid;
    net["sta_connected"]    = (WiFi.status() == WL_CONNECTED);
    net["sta_ip"]           = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "";

    JsonObject c = CREATE_JSON_OBJ(doc, "config");
    c["cloud_enabled"]   = cfg.cloudEnabled;
    c["api_key_masked"]  = cfg.apiKey;
    c["tank_full_cm"]    = cfg.tankFullCm;
    c["tank_empty_cm"]   = cfg.tankEmptyCm;
    c["fan_temp_on"]     = cfg.fanTempOn;
    c["mist_temp_on"]    = cfg.mistTempOn;
    c["mist_max_rh"]     = cfg.mistMaxRh;
    c["gas_warn_adc"]    = cfg.gasWarnAdc;
  }

  String out;
  serializeJson(doc, out);
  return out;
}

void sendTelemetryAndSyncConfig() {
  if (WiFi.status() != WL_CONNECTED) {
    DBG_PRINTLN("[CLOUD] Dilewati: Wi-Fi rumah (STA) belum tersambung.");
    return;
  }

  String body = buildTelemetryJson(false);

  WiFiClientSecure client;
#if HTTPS_SKIP_CERT_VERIFY
  client.setInsecure();
#else
  client.setCACert(ROOT_CA_CERT);
#endif

  HTTPClient http;
  http.setTimeout(8000);
  esp_task_wdt_reset();
  if (http.begin(client, API_TELEMETRY_URL)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + cfg.apiKey);
    http.addHeader("X-Device-ID", cfg.deviceId);

    int code = http.POST(body);
    esp_task_wdt_reset();
    if (code > 0) {
      DBG_PRINTF("[CLOUD] POST %s -> HTTP %d\n", API_TELEMETRY_URL, code);
      if (code == 200 || code == 201) {
        String resp = http.getString();
        if (resp.length() > 2) processServerResponse(resp);
      }
    } else {
      DBG_PRINTF("[CLOUD] Gagal kirim: %s\n", http.errorToString(code).c_str());
    }
    http.end();
  }
}

void processServerResponse(const String& payload) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument resp;
#else
  StaticJsonDocument<1024> resp;
#endif
  if (deserializeJson(resp, payload)) return;

  bool changed = false, manualUpdated = false;

  if (resp["commands"]["reset_water_fault"] | false) {
    act.waterPumpFault = false;
    act.waterFaultReason = "";
  }
  if (!resp["config"].isNull()) {
    JsonObject c = resp["config"];
    if (!c["mode"].isNull()) {
      bool newAuto = (String((const char*)c["mode"]) == "AUTO");
      if (newAuto != cfg.autoMode) { cfg.autoMode = newAuto; changed = true; }
    }
    if (!c["manual_relays"].isNull()) {
      JsonObject mr = c["manual_relays"];
      if (!mr["r1_misting"].isNull())    { cfg.manualR1Mist  = mr["r1_misting"].as<bool>();    manualUpdated = true; }
      if (!mr["r2_fan"].isNull())        { cfg.manualR2Fan   = mr["r2_fan"].as<bool>();        manualUpdated = true; }
      if (!mr["r3_water_pump"].isNull()) { cfg.manualR3Water = mr["r3_water_pump"].as<bool>(); manualUpdated = true; }
      if (!mr["r4_light"].isNull())      { cfg.manualR4Light = mr["r4_light"].as<bool>();      manualUpdated = true; }
    }
    if (!c["fan_temp_on"].isNull())      { cfg.fanTempOn      = c["fan_temp_on"].as<float>(); changed = true; }
    if (!c["fan_temp_off"].isNull())     { cfg.fanTempOff     = c["fan_temp_off"].as<float>(); changed = true; }
    if (!c["mist_temp_on"].isNull())     { cfg.mistTempOn     = c["mist_temp_on"].as<float>(); changed = true; }
    if (!c["mist_max_rh"].isNull())      { cfg.mistMaxRh      = c["mist_max_rh"].as<float>(); changed = true; }
    if (!c["mist_on_sec"].isNull())      { cfg.mistOnSec      = c["mist_on_sec"].as<uint16_t>(); changed = true; }
    if (!c["mist_cooldown_sec"].isNull()){ cfg.mistCooldownS  = c["mist_cooldown_sec"].as<uint16_t>(); changed = true; }
    if (!c["gas_warn_adc"].isNull())     { cfg.gasWarnAdc     = c["gas_warn_adc"].as<int>(); changed = true; }
    if (!c["gas_danger_adc"].isNull())   { cfg.gasDangerAdc   = c["gas_danger_adc"].as<int>(); changed = true; }
    if (!c["tank_full_cm"].isNull())     { cfg.tankFullCm     = c["tank_full_cm"].as<float>(); changed = true; }
    if (!c["tank_empty_cm"].isNull())    { cfg.tankEmptyCm    = c["tank_empty_cm"].as<float>(); changed = true; }
    if (!c["water_low_pct"].isNull())    { cfg.waterLowPct    = c["water_low_pct"].as<float>(); changed = true; }
    if (!c["water_high_pct"].isNull())   { cfg.waterHighPct   = c["water_high_pct"].as<float>(); changed = true; }
    if (!c["pump_max_run_sec"].isNull()) { cfg.pumpMaxRunSec  = c["pump_max_run_sec"].as<uint16_t>(); changed = true; }
    if (!c["light_morn_start"].isNull()) { cfg.lightMornStart = c["light_morn_start"].as<uint16_t>(); changed = true; }
    if (!c["light_morn_end"].isNull())   { cfg.lightMornEnd   = c["light_morn_end"].as<uint16_t>(); changed = true; }
    if (!c["light_eve_start"].isNull())  { cfg.lightEveStart  = c["light_eve_start"].as<uint16_t>(); changed = true; }
    if (!c["light_eve_end"].isNull())    { cfg.lightEveEnd    = c["light_eve_end"].as<uint16_t>(); changed = true; }

    if (changed) saveConfig();
    if (changed || manualUpdated) {
      evaluateAutomation();
      applyRelays(true);
    }
  }
}
