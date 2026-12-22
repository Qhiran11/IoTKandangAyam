/*
 * ============================================================================
 * MODUL 06 - JSON SNAPSHOT RINGAN (/api/live & /api/config) & HTTPS CLOUD (v4.1)
 * ============================================================================
 * Arsitektur:
 *   Website (banuamanu.id) = SERVER penyedia REST API (Pemilik Restoran)
 *   ESP32 (.ino ini)       = CLIENT pengirim JSON POST & penerima balasan config
 * Optimasi v4.1:
 *   - Semua JSON dibangun dari SystemSnapshot (Mutex dikunci < 0.2 ms!).
 *   - /api/live hanya mengirim angka sensor/relay/health (~750 B -> super cepat!).
 *   - /api/config mengirim seluruh 42 variabel dinamis sekali saat halaman dibuka.
 * ============================================================================
 */

static void appendConfigFields(JsonObject& c, const CoopConfig& cfgSnap) {
  c["manual_timeout_min"] = cfgSnap.manualTimeoutMin;
  c["tank_full_cm"]       = cfgSnap.tankFullCm;
  c["tank_empty_cm"]      = cfgSnap.tankEmptyCm;
  c["us_min_valid_cm"]    = cfgSnap.usMinValidCm;
  c["water_low_pct"]      = cfgSnap.waterLowPct;
  c["water_high_pct"]     = cfgSnap.waterHighPct;
  c["pump_max_run_sec"]   = cfgSnap.pumpMaxRunSec;
  c["pump_dryrun_sec"]    = cfgSnap.pumpDryRunSec;
  c["pump_max_per_hr"]    = cfgSnap.pumpMaxPerHour;
  c["use_float_switch"]   = cfgSnap.useFloatSwitch;
  c["us_enabled"]         = cfgSnap.usEnabled;

  c["fan_temp_on"]        = cfgSnap.fanTempOn;
  c["fan_temp_off"]       = cfgSnap.fanTempOff;
  c["fan_thi_on"]         = cfgSnap.fanThiOn;
  c["fan_thi_off"]        = cfgSnap.fanThiOff;
  c["fan_rh_on"]          = cfgSnap.fanRhOn;
  c["fan_rh_off"]         = cfgSnap.fanRhOff;

  c["mist_temp_on"]       = cfgSnap.mistTempOn;
  c["mist_temp_off"]      = cfgSnap.mistTempOff;
  c["mist_max_rh"]        = cfgSnap.mistMaxRh;
  c["mist_on_sec"]        = cfgSnap.mistOnSec;
  c["mist_cooldown_sec"]  = cfgSnap.mistCooldownS;

  c["gas_enabled"]        = cfgSnap.gasEnabled;
  c["gas_safe_adc"]       = cfgSnap.gasSafeAdc;
  c["gas_warn_adc"]       = cfgSnap.gasWarnAdc;
  c["gas_danger_adc"]     = cfgSnap.gasDangerAdc;

  c["dht_temp_offset"]    = cfgSnap.dhtTempOffset;
  c["dht_hum_offset"]     = cfgSnap.dhtHumOffset;
  c["dht4_inside_coop"]   = cfgSnap.dht4InsideCoop;
  c["ds18_in_coop_avg"]   = cfgSnap.ds18InCoopAvg;
  c["water_temp_warn_c"]  = cfgSnap.waterTempWarnC;

  c["light_enabled"]      = cfgSnap.lightEnabled;
  c["light_morn_start"]   = cfgSnap.lightMornStart;
  c["light_morn_end"]     = cfgSnap.lightMornEnd;
  c["light_eve_start"]    = cfgSnap.lightEveStart;
  c["light_eve_end"]      = cfgSnap.lightEveEnd;
  c["gmt_offset_hr"]      = cfgSnap.gmtOffsetHr;

  // Flexible Relay Channel Mapping (R1..R4)
  c["ch_mist"]            = cfgSnap.chMist;
  c["ch_fan"]             = cfgSnap.chFan;
  c["ch_water"]           = cfgSnap.chWater;
  c["ch_light"]           = cfgSnap.chLight;

  c["ap_duration_sec"]    = cfgSnap.apDurationSec;
  c["telemetry_sec"]      = cfgSnap.telemetrySec;
  c["cloud_enabled"]      = cfgSnap.cloudEnabled;
  c["api_url"]            = cfgSnap.apiUrl;
}

String buildLiveJsonFromSnapshot(const SystemSnapshot& s, bool includeConfig) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<3584> doc;
#endif

  doc["device_id"]        = s.cfg.deviceId;
  doc["firmware_version"] = FIRMWARE_VERSION;
  doc["sensor_profile"]   = "4xDHT22_1xDS18B20";
  doc["uptime_sec"]       = millis() / 1000UL;
  doc["wifi_rssi"]        = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
  doc["mode"]             = s.cfg.autoMode ? "AUTO" : "MANUAL";
  doc["arduino_online"]   = s.act.arduinoOnline;

  // 4x Sensor DHT
  const char* zoneNames[4] = {"zone1_left", "zone2_mid", "zone3_right", "zone4_top_or_out"};
  JsonArray zones = CREATE_JSON_ARR(doc, "dht_zones");
  for (int i = 0; i < 4; i++) {
    JsonObject z = ADD_JSON_OBJ(zones);
    z["zone"] = zoneNames[i];
    z["pin"]  = DHT_PINS[i];
    z["ok"]   = s.data.dhtZones[i].ok;
    if (s.data.dhtZones[i].ok) {
      z["temp_c"]       = roundf(s.data.dhtZones[i].temp * 10.0f) / 10.0f;
      z["humidity_pct"] = roundf(s.data.dhtZones[i].hum * 10.0f) / 10.0f;
    } else {
      z["temp_c"]       = nullptr;
      z["humidity_pct"] = nullptr;
    }
  }

  // 1x DS18B20 Waterproof
  JsonObject dsObj = CREATE_JSON_OBJ(doc, "waterproof_probe");
  dsObj["role"] = s.cfg.ds18InCoopAvg ? "coop_wet_zone" : "drinking_water";
  dsObj["pin"]  = PIN_DS18_WATERPROOF;
  dsObj["ok"]   = s.data.dsOk;
  if (s.data.dsOk) dsObj["temp_c"] = roundf(s.data.dsTemp * 100.0f) / 100.0f;
  else             dsObj["temp_c"] = nullptr;

  // Iklim & THI
  JsonObject clim = CREATE_JSON_OBJ(doc, "climate");
  if (!isnan(s.data.tempCoopAvg)) clim["coop_avg_temp_c"] = roundf(s.data.tempCoopAvg * 10.0f) / 10.0f;
  else                            clim["coop_avg_temp_c"] = nullptr;
  if (!isnan(s.data.tempCoopMax)) clim["coop_max_temp_c"] = roundf(s.data.tempCoopMax * 10.0f) / 10.0f;
  else                            clim["coop_max_temp_c"] = nullptr;
  clim["temp_gradient_c"] = roundf(s.data.tempDelta * 10.0f) / 10.0f;
  if (s.data.anyHumOk) {
    clim["coop_avg_humidity_pct"] = roundf(s.data.humCoopAvg * 10.0f) / 10.0f;
    clim["coop_max_humidity_pct"] = roundf(s.data.humCoopMax * 10.0f) / 10.0f;
  } else {
    clim["coop_avg_humidity_pct"] = nullptr;
    clim["coop_max_humidity_pct"] = nullptr;
  }
  if (!isnan(s.data.thi)) clim["thi"] = roundf(s.data.thi * 10.0f) / 10.0f;
  else                    clim["thi"] = nullptr;
  clim["thermal_status"] = s.data.thermalStatus;

  // Gas MQ
  JsonObject gas = CREATE_JSON_OBJ(doc, "gas");
  gas["enabled"]    = s.cfg.gasEnabled;
  gas["adc_raw"]    = s.data.gasAdcRaw;
  gas["adc_ema"]    = (int)roundf(s.data.gasAdcEma);
  gas["voltage_v"]  = roundf(s.data.gasVoltage * 100.0f) / 100.0f;
  gas["preheating"] = s.data.gasPreheating;
  gas["status"]     = s.data.gasStatus;

  // Air Minum
  JsonObject water = CREATE_JSON_OBJ(doc, "water");
  water["enabled"] = s.cfg.usEnabled;
  if (s.data.waterSensorOk) {
    water["distance_cm"] = roundf(s.data.waterDistCm * 10.0f) / 10.0f;
    water["level_pct"]   = roundf(s.data.waterPct * 10.0f) / 10.0f;
  } else {
    water["distance_cm"] = nullptr;
    water["level_pct"]   = nullptr;
  }
  water["float_full"]      = s.data.floatSwitchFull;
  water["pump_fault"]      = s.act.waterPumpFault;
  water["fault_reason"]    = s.act.waterFaultReason;
  water["cycles_this_hr"]  = s.act.pumpCyclesThisHour;
  water["pump_max_per_hr"] = s.cfg.pumpMaxPerHour;

  // Relay + Channel Mapping aktif (agar UI Monitor langsung tahu R1..R4!)
  JsonObject relays = CREATE_JSON_OBJ(doc, "relays");
  relays["r1_misting"]    = s.act.r1Mist;
  relays["r2_fan"]        = s.act.r2Fan;
  relays["r3_water_pump"] = s.act.r3Water;
  relays["r4_light"]      = s.act.r4Light;
  relays["ch_mist"]       = s.cfg.chMist;
  relays["ch_fan"]        = s.cfg.chFan;
  relays["ch_water"]      = s.cfg.chWater;
  relays["ch_light"]      = s.cfg.chLight;

  // Kesehatan & Failsafe Sistem v4.1
  JsonObject hlth = CREATE_JSON_OBJ(doc, "health");
  hlth["fault_mask"]      = s.health.faultMask;
  hlth["fault_summary"]   = formatFaultSummaryFromMask(s.health.faultMask);
  hlth["critical"]        = ((s.health.faultMask & CRITICAL_FAULT_MASK) != 0);
  hlth["sensor_warning"]  = ((s.health.faultMask & SENSOR_WARNING_MASK) != 0);
  hlth["last_reset"]      = s.health.lastResetReason;
  hlth["boot_count"]      = s.health.bootCount;
  hlth["abnormal_resets"] = s.health.abnormalResetCnt;
  hlth["free_heap"]       = ESP.getFreeHeap();

  // Status Jaringan & Smart AP Ringan (selalu disertakan untuk Local UI)
  JsonObject net = CREATE_JSON_OBJ(doc, "network");
  long remDiff = (long)(s.apState.apDeadlineMs - millis());
  net["ap_active"]          = s.apState.apActive;
  net["ap_remaining_sec"]   = (s.apState.apActive && remDiff > 0) ? (uint32_t)(remDiff / 1000L) : 0;
  net["ap_clients"]         = s.apState.apClients;
  net["sta_ssid"]           = s.cfg.staSsid;
  net["sta_connected"]      = (WiFi.status() == WL_CONNECTED);
  net["sta_ip"]             = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "";
  net["manual_timeout_min"] = s.cfg.manualTimeoutMin;
  net["water_temp_warn_c"]  = s.cfg.waterTempWarnC;
  net["ds18_in_coop_avg"]   = s.cfg.ds18InCoopAvg;

  if (includeConfig) {
    JsonObject c = CREATE_JSON_OBJ(doc, "config");
    appendConfigFields(c, s.cfg);
  }

  String out;
  out.reserve(includeConfig ? 2400 : 1150);
  serializeJson(doc, out);
  return out;
}

String buildConfigOnlyJsonFromSnapshot(const SystemSnapshot& s) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<2048> doc;
#endif
  doc["device_id"] = s.cfg.deviceId;
  doc["sta_ssid"]  = s.cfg.staSsid;
  JsonObject c = CREATE_JSON_OBJ(doc, "config");
  appendConfigFields(c, s.cfg);

  String out;
  out.reserve(1200);
  serializeJson(doc, out);
  return out;
}

String buildTelemetryJson(bool includeLocalConfig) {
  SystemSnapshot snap;
  captureSnapshot(snap);
  return buildLiveJsonFromSnapshot(snap, includeLocalConfig);
}

void sendTelemetryAndSyncConfig() {
  if (WiFi.status() != WL_CONNECTED) {
    DBG_PRINTLN("[CLOUD] Dilewati: Wi-Fi rumah (STA) belum tersambung.");
    return;
  }

  SystemSnapshot snap;
  captureSnapshot(snap);
  String body = buildLiveJsonFromSnapshot(snap, false);

  WiFiClientSecure client;
#if HTTPS_SKIP_CERT_VERIFY
  client.setInsecure();
#else
  client.setCACert(ROOT_CA_CERT);
#endif

  HTTPClient http;
  http.setTimeout(7000);
  if (http.begin(client, snap.cfg.apiUrl)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + snap.cfg.apiKey);
    http.addHeader("X-Device-ID", snap.cfg.deviceId);

    int code = http.POST(body);
    if (code == 200 || code == 201) {
      xSemaphoreTake(xStateMutex, portMAX_DELAY);
      health.cloudFailStreak = 0;
      health.cloudNextTryMs  = 0;
      xSemaphoreGive(xStateMutex);

      DBG_PRINTF("[CLOUD] POST %s -> HTTP %d [OK]\n", snap.cfg.apiUrl, code);
      String resp = http.getString();
      if (resp.length() > 2) processServerResponse(resp);
    } else {
      xSemaphoreTake(xStateMutex, portMAX_DELAY);
      if (health.cloudFailStreak < 5) health.cloudFailStreak++;
      unsigned long backoffSec = (unsigned long)(15UL << (health.cloudFailStreak - 1));
      if (backoffSec > 300UL) backoffSec = 300UL;
      health.cloudNextTryMs = millis() + (backoffSec * 1000UL);
      xSemaphoreGive(xStateMutex);

      DBG_PRINTF("[CLOUD] Gagal (HTTP %d) -> coba lagi %lu dtk.\n", code, backoffSec);
    }
    http.end();
  }
}

void processServerResponse(const String& payload) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument resp;
#else
  StaticJsonDocument<1536> resp;
#endif
  if (deserializeJson(resp, payload)) return;

  bool changed = false, manualUpdated = false;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  if (resp["commands"]["reset_water_fault"] | false) {
    act.waterPumpFault      = false;
    act.waterFaultReason[0] = '\0';
    act.pumpCyclesThisHour  = 0;
    manualUpdated           = true;
  }
  if (!resp["config"].isNull()) {
    JsonObject c = resp["config"];
    if (!c["mode"].isNull()) {
      bool newAuto = (String((const char*)c["mode"]) == "AUTO");
      if (newAuto != cfg.autoMode) {
        cfg.autoMode = newAuto;
        if (!cfg.autoMode) act.manualActivityMs = millis();
        changed = true;
      }
    }
    if (!c["manual_relays"].isNull()) {
      JsonObject mr = c["manual_relays"];
      if (!mr["r1_misting"].isNull())    { cfg.manualR1Mist  = mr["r1_misting"].as<bool>();    manualUpdated = true; }
      if (!mr["r2_fan"].isNull())        { cfg.manualR2Fan   = mr["r2_fan"].as<bool>();        manualUpdated = true; }
      if (!mr["r3_water_pump"].isNull()) { cfg.manualR3Water = mr["r3_water_pump"].as<bool>(); manualUpdated = true; }
      if (!mr["r4_light"].isNull())      { cfg.manualR4Light = mr["r4_light"].as<bool>();      manualUpdated = true; }
      if (manualUpdated) act.manualActivityMs = millis();
    }
    if (!c["tank_full_cm"].isNull())     { cfg.tankFullCm     = c["tank_full_cm"].as<float>(); changed = true; }
    if (!c["tank_empty_cm"].isNull())    { cfg.tankEmptyCm    = c["tank_empty_cm"].as<float>(); changed = true; }
    if (!c["water_low_pct"].isNull())    { cfg.waterLowPct    = c["water_low_pct"].as<float>(); changed = true; }
    if (!c["water_high_pct"].isNull())   { cfg.waterHighPct   = c["water_high_pct"].as<float>(); changed = true; }
    if (!c["fan_temp_on"].isNull())      { cfg.fanTempOn      = c["fan_temp_on"].as<float>(); changed = true; }
    if (!c["fan_temp_off"].isNull())     { cfg.fanTempOff     = c["fan_temp_off"].as<float>(); changed = true; }
    if (!c["mist_temp_on"].isNull())     { cfg.mistTempOn     = c["mist_temp_on"].as<float>(); changed = true; }
    if (!c["mist_max_rh"].isNull())      { cfg.mistMaxRh      = c["mist_max_rh"].as<float>(); changed = true; }
    if (!c["mist_on_sec"].isNull())      { cfg.mistOnSec      = c["mist_on_sec"].as<uint16_t>(); changed = true; }
    if (!c["mist_cooldown_sec"].isNull()){ cfg.mistCooldownS  = c["mist_cooldown_sec"].as<uint16_t>(); changed = true; }
    if (!c["gas_warn_adc"].isNull())     { cfg.gasWarnAdc     = c["gas_warn_adc"].as<int>(); changed = true; }
    if (!c["gas_danger_adc"].isNull())   { cfg.gasDangerAdc   = c["gas_danger_adc"].as<int>(); changed = true; }
    if (!c["pump_max_run_sec"].isNull()) { cfg.pumpMaxRunSec  = c["pump_max_run_sec"].as<uint16_t>(); changed = true; }
    if (!c["light_morn_start"].isNull()) { cfg.lightMornStart = c["light_morn_start"].as<uint16_t>(); changed = true; }
    if (!c["light_morn_end"].isNull())   { cfg.lightMornEnd   = c["light_morn_end"].as<uint16_t>(); changed = true; }
    if (!c["light_eve_start"].isNull())  { cfg.lightEveStart  = c["light_eve_start"].as<uint16_t>(); changed = true; }
    if (!c["light_eve_end"].isNull())    { cfg.lightEveEnd    = c["light_eve_end"].as<uint16_t>(); changed = true; }
    if (!c["ch_mist"].isNull())          { cfg.chMist         = c["ch_mist"].as<uint8_t>(); changed = true; }
    if (!c["ch_fan"].isNull())           { cfg.chFan          = c["ch_fan"].as<uint8_t>(); changed = true; }
    if (!c["ch_water"].isNull())         { cfg.chWater        = c["ch_water"].as<uint8_t>(); changed = true; }
    if (!c["ch_light"].isNull())         { cfg.chLight        = c["ch_light"].as<uint8_t>(); changed = true; }
  }
  xSemaphoreGive(xStateMutex);

  if (changed) saveConfig();
  if (changed || manualUpdated) {
    gForceControlEval = true;
    gForceRelaySync   = true;
  }
}
