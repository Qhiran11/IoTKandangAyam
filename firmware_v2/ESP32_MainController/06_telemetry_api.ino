/*
 * ============================================================================
 * MODUL 06 — KOMUNIKASI HTTPS TELEMETRI & REMOTE CONFIG (BANUAMANU.ID)
 * ============================================================================
 * Mengirim payload JSON sensor & aktuator ke POST /api/v1/telemetry lalu
 * langsung menerapkan perintah & konfigurasi terbaru pada respons HTTP 200.
 * Lihat kontrak lengkap di: docs/03_SPESIFIKASI_API_BANUAMANU.md
 * ============================================================================
 */

void sendTelemetryAndSyncConfig() {
  if (WiFi.status() != WL_CONNECTED) return;

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<1536> doc;
#endif

  doc["device_id"]        = cfg.deviceId;
  doc["firmware_version"] = FIRMWARE_VERSION;
  doc["uptime_sec"]       = millis() / 1000UL;
  doc["wifi_rssi"]        = WiFi.RSSI();
  doc["mode"]             = cfg.autoMode ? "AUTO" : "MANUAL";
  doc["arduino_online"]   = act.arduinoOnline;

  // Sensor Suhu 4x Waterproof DS18B20
  JsonObject temp = CREATE_JSON_OBJ(doc, "temperature");
  if (data.t1Ok) temp["zone1_left_c"]  = roundf(data.t1 * 100.0f) / 100.0f; else temp["zone1_left_c"]  = nullptr;
  if (data.t2Ok) temp["zone2_mid_c"]   = roundf(data.t2 * 100.0f) / 100.0f; else temp["zone2_mid_c"]   = nullptr;
  if (data.t3Ok) temp["zone3_right_c"] = roundf(data.t3 * 100.0f) / 100.0f; else temp["zone3_right_c"] = nullptr;
  if (data.t4Ok) temp["zone4_water_c"] = roundf(data.t4 * 100.0f) / 100.0f; else temp["zone4_water_c"] = nullptr;
  if (!isnan(data.tempCoopAvg)) temp["coop_avg_c"] = roundf(data.tempCoopAvg * 100.0f) / 100.0f; else temp["coop_avg_c"] = nullptr;
  if (!isnan(data.tempCoopMax)) temp["coop_max_c"] = roundf(data.tempCoopMax * 100.0f) / 100.0f; else temp["coop_max_c"] = nullptr;
  temp["gradient_delta_c"] = roundf(data.tempDelta * 100.0f) / 100.0f;

  // Sensor DHT22 (V182) & THI
  JsonObject climate = CREATE_JSON_OBJ(doc, "climate");
  if (data.dhtOk) {
    climate["dht_temp_c"]   = roundf(data.dhtTemp * 10.0f) / 10.0f;
    climate["humidity_pct"] = roundf(data.dhtHum * 10.0f) / 10.0f;
  } else {
    climate["dht_temp_c"]   = nullptr;
    climate["humidity_pct"] = nullptr;
  }
  if (!isnan(data.thi)) climate["thi"] = roundf(data.thi * 10.0f) / 10.0f; else climate["thi"] = nullptr;
  climate["thermal_status"] = data.thermalStatus;

  // Sensor Gas Amonia / Kualitas Udara
  JsonObject gas = CREATE_JSON_OBJ(doc, "gas");
  gas["adc_raw"]    = data.gasAdcRaw;
  gas["adc_ema"]    = (int)roundf(data.gasAdcEma);
  gas["voltage_v"]  = roundf(data.gasVoltage * 100.0f) / 100.0f;
  gas["preheating"] = data.gasPreheating;
  gas["status"]     = data.gasStatus;

  // Sensor Air Minum (Ultrasonik + Float Switch)
  JsonObject water = CREATE_JSON_OBJ(doc, "water");
  if (data.waterSensorOk) {
    water["distance_cm"] = roundf(data.waterDistCm * 10.0f) / 10.0f;
    water["level_pct"]   = roundf(data.waterPct * 10.0f) / 10.0f;
  } else {
    water["distance_cm"] = nullptr;
    water["level_pct"]   = nullptr;
  }
  water["float_full"]    = data.floatSwitchFull;
  water["pump_fault"]    = act.waterPumpFault;
  water["fault_reason"]  = act.waterFaultReason;

  // Status 4 Aktuator
  JsonObject relays = CREATE_JSON_OBJ(doc, "relays");
  relays["r1_misting"]    = act.r1Mist;
  relays["r2_fan"]        = act.r2Fan;
  relays["r3_water_pump"] = act.r3Water;
  relays["r4_light"]      = act.r4Light;

  String body;
  serializeJson(doc, body);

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
      Serial.printf("[WEB] POST %s -> HTTP %d\n", API_TELEMETRY_URL, code);
      if (code == 200 || code == 201) {
        String resp = http.getString();
        if (resp.length() > 2) {
          processServerResponse(resp);
        }
      }
    } else {
      Serial.printf("[WEB] Gagal kirim: %s\n", http.errorToString(code).c_str());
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

  DeserializationError err = deserializeJson(resp, payload);
  if (err) return;

  bool changed = false;
  bool manualUpdated = false;

  // 1. Perintah reset lockout pompa air minum dari dashboard web
  if (resp["commands"]["reset_water_fault"] | false) {
    act.waterPumpFault = false;
    act.waterFaultReason = "";
    Serial.println("[WEB] Fault pompa air minum di-reset dari dashboard.");
  }

  // 2. Sinkronisasi Mode (AUTO / MANUAL) & Override Manual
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

    if (changed) {
      saveConfig();
    }
    if (changed || manualUpdated) {
      evaluateAutomation();
      applyRelays(true);
    }
  }
}
