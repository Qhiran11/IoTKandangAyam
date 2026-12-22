/*
 * ============================================================================
 * MODUL 08 - LOCAL WEB SERVER (PORT 80) + KONTROL SMART HOTSPOT AP (v3.0)
 * ============================================================================
 */

void registerWebRoutes() {
  webServer.on("/", HTTP_GET, handleHttpRoot);
  webServer.on("/api/status", HTTP_GET, handleHttpStatus);
  webServer.on("/api/control", HTTP_POST, handleHttpControl);
  webServer.on("/api/settings", HTTP_POST, handleHttpSettings);
  webServer.on("/api/ap", HTTP_POST, handleHttpApAction);
  webServer.onNotFound([]() {
    if (apState.apActive) {
      webServer.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
      webServer.send(302, "text/plain", "");
    } else {
      webServer.send(404, "text/plain", "Not Found");
    }
  });
}

void handleHttpRoot() {
  if (apState.apActive) extendHotspot(AP_CLIENT_GRACE_SEC);
  webServer.send_P(200, "text/html", INDEX_HTML);
}

void handleHttpStatus() {
  if (apState.apActive) extendHotspot(AP_CLIENT_GRACE_SEC);
  webServer.send(200, "application/json", buildTelemetryJson(true));
}

void handleHttpControl() {
  if (apState.apActive) extendHotspot(AP_CLIENT_GRACE_SEC);
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"error\":\"no body\"}");
    return;
  }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument req;
#else
  StaticJsonDocument<512> req;
#endif
  if (deserializeJson(req, webServer.arg("plain"))) {
    webServer.send(400, "application/json", "{\"error\":\"bad json\"}");
    return;
  }

  if (req["reset_water_fault"] | false) {
    act.waterPumpFault = false;
    act.waterFaultReason = "";
  }
  if (!req["mode"].isNull()) {
    bool newAuto = (String((const char*)req["mode"]) == "AUTO");
    if (newAuto != cfg.autoMode) {
      cfg.autoMode = newAuto;
      if (!cfg.autoMode) {
        cfg.manualR1Mist  = act.r1Mist;
        cfg.manualR2Fan   = act.r2Fan;
        cfg.manualR3Water = act.r3Water;
        cfg.manualR4Light = act.r4Light;
      }
      saveConfig();
    }
  }
  if (!req["manual_relays"].isNull()) {
    JsonObject mr = req["manual_relays"];
    if (!mr["r1_misting"].isNull())    cfg.manualR1Mist  = mr["r1_misting"].as<bool>();
    if (!mr["r2_fan"].isNull())        cfg.manualR2Fan   = mr["r2_fan"].as<bool>();
    if (!mr["r3_water_pump"].isNull()) cfg.manualR3Water = mr["r3_water_pump"].as<bool>();
    if (!mr["r4_light"].isNull())      cfg.manualR4Light = mr["r4_light"].as<bool>();
  }

  evaluateAutomation();
  applyRelays(true);
  webServer.send(200, "application/json", "{\"status\":\"ok\"}");
}

void handleHttpSettings() {
  if (apState.apActive) extendHotspot(AP_INITIAL_TIMEOUT_SEC);
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"error\":\"no body\"}");
    return;
  }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument req;
#else
  StaticJsonDocument<1024> req;
#endif
  if (deserializeJson(req, webServer.arg("plain"))) {
    webServer.send(400, "application/json", "{\"error\":\"bad json\"}");
    return;
  }

  bool wifiChanged = false;
  if (!req["sta_ssid"].isNull()) {
    const char* s = req["sta_ssid"];
    if (strcmp(cfg.staSsid, s) != 0) {
      strncpy(cfg.staSsid, s, sizeof(cfg.staSsid) - 1);
      cfg.staSsid[sizeof(cfg.staSsid) - 1] = '\0';
      wifiChanged = true;
    }
  }
  if (!req["sta_pass"].isNull()) {
    const char* p = req["sta_pass"];
    if (strlen(p) > 0) {
      strncpy(cfg.staPass, p, sizeof(cfg.staPass) - 1);
      cfg.staPass[sizeof(cfg.staPass) - 1] = '\0';
      wifiChanged = true;
    }
  }
  if (!req["cloud_enabled"].isNull()) cfg.cloudEnabled = req["cloud_enabled"].as<bool>();
  if (!req["device_id"].isNull() && strlen((const char*)req["device_id"]) > 0) {
    strncpy(cfg.deviceId, (const char*)req["device_id"], sizeof(cfg.deviceId) - 1);
    cfg.deviceId[sizeof(cfg.deviceId) - 1] = '\0';
  }
  if (!req["api_key"].isNull() && strlen((const char*)req["api_key"]) > 0) {
    strncpy(cfg.apiKey, (const char*)req["api_key"], sizeof(cfg.apiKey) - 1);
    cfg.apiKey[sizeof(cfg.apiKey) - 1] = '\0';
  }
  if (!req["tank_full_cm"].isNull())  cfg.tankFullCm  = req["tank_full_cm"].as<float>();
  if (!req["tank_empty_cm"].isNull()) cfg.tankEmptyCm = req["tank_empty_cm"].as<float>();
  if (!req["fan_temp_on"].isNull()) {
    cfg.fanTempOn  = req["fan_temp_on"].as<float>();
    cfg.fanTempOff = cfg.fanTempOn - 1.5f;
  }
  if (!req["mist_temp_on"].isNull()) {
    cfg.mistTempOn  = req["mist_temp_on"].as<float>();
    cfg.mistTempOff = cfg.mistTempOn - 1.5f;
  }
  if (!req["mist_max_rh"].isNull()) cfg.mistMaxRh = req["mist_max_rh"].as<float>();
  if (!req["gas_warn_adc"].isNull()) {
    cfg.gasWarnAdc = req["gas_warn_adc"].as<int>();
    cfg.gasSafeAdc = max(200, cfg.gasWarnAdc - 300);
  }

  saveConfig();
  if (wifiChanged) {
    WiFi.disconnect(false);
    if (strlen(cfg.staSsid) > 0 && apState.apActive) {
      WiFi.mode(WIFI_AP_STA);
    }
    connectStaIfConfigured();
  }
  webServer.send(200, "application/json", "{\"status\":\"saved\"}");
}

void handleHttpApAction() {
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"error\":\"no body\"}");
    return;
  }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument req;
#else
  StaticJsonDocument<256> req;
#endif
  if (deserializeJson(req, webServer.arg("plain"))) {
    webServer.send(400, "application/json", "{\"error\":\"bad json\"}");
    return;
  }

  String action = req["action"] | "";
  if (action == "extend") {
    extendHotspot(AP_INITIAL_TIMEOUT_SEC);
    webServer.send(200, "application/json", "{\"status\":\"extended\"}");
  } else if (action == "off") {
    webServer.send(200, "application/json", "{\"status\":\"stopping\"}");
    delay(200);
    stopHotspot("WEB_USER_OFF");
  } else {
    webServer.send(400, "application/json", "{\"error\":\"unknown action\"}");
  }
}
