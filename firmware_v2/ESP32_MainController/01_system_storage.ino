/*
 * ============================================================================
 * MODUL 01 — HARDWARE WATCHDOG & PENYIMPANAN KONFIGURASI NVS (PREFERENCES)
 * ============================================================================
 * Bagian dari sketch ESP32_MainController (BanuaManu Smart Layer Coop v2.0).
 * ============================================================================
 */

// ============================================================================
// WATCHDOG COMPATIBLE ESP32 CORE v2.x & v3.x
// ============================================================================
void initWatchdog() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t wdtCfg = {
    .timeout_ms     = ESP_WDT_TIMEOUT_SEC * 1000,
    .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
    .trigger_panic  = true
  };
  if (esp_task_wdt_reconfigure(&wdtCfg) != ESP_OK) {
    esp_task_wdt_init(&wdtCfg);
  }
#else
  esp_task_wdt_init(ESP_WDT_TIMEOUT_SEC, true);
#endif
  esp_task_wdt_add(NULL);
  Serial.printf("[WDT] Watchdog aktif (%d detik)\n", ESP_WDT_TIMEOUT_SEC);
}

// ============================================================================
// PENYIMPANAN KONFIGURASI NVS (PREFERENCES)
// ============================================================================
void loadConfig() {
  prefs.begin("banuamanu", true);
  cfg.autoMode       = prefs.getBool("autoMode", true);
  cfg.fanTempOn      = prefs.getFloat("fanTOn", DEFAULT_FAN_TEMP_ON);
  cfg.fanTempOff     = prefs.getFloat("fanTOff", DEFAULT_FAN_TEMP_OFF);
  cfg.fanThiOn       = prefs.getFloat("fanThiOn", DEFAULT_FAN_THI_ON);
  cfg.fanThiOff      = prefs.getFloat("fanThiOff", DEFAULT_FAN_THI_OFF);
  cfg.fanRhOn        = prefs.getFloat("fanRhOn", DEFAULT_FAN_RH_ON);
  cfg.fanRhOff       = prefs.getFloat("fanRhOff", DEFAULT_FAN_RH_OFF);

  cfg.gasWarnAdc     = prefs.getInt("gasWarn", DEFAULT_GAS_WARN_ADC);
  cfg.gasDangerAdc   = prefs.getInt("gasDang", DEFAULT_GAS_DANGER_ADC);
  cfg.gasSafeAdc     = prefs.getInt("gasSafe", DEFAULT_GAS_SAFE_ADC);

  cfg.mistTempOn     = prefs.getFloat("mistTOn", DEFAULT_MIST_TEMP_ON);
  cfg.mistTempOff    = prefs.getFloat("mistTOff", DEFAULT_MIST_TEMP_OFF);
  cfg.mistMaxRh      = prefs.getFloat("mistRh", DEFAULT_MIST_MAX_RH);
  cfg.mistOnSec      = prefs.getUShort("mistOnS", DEFAULT_MIST_ON_SEC);
  cfg.mistCooldownS  = prefs.getUShort("mistCdS", DEFAULT_MIST_COOLDOWN_SEC);

  cfg.tankFullCm     = prefs.getFloat("tankFull", DEFAULT_TANK_FULL_CM);
  cfg.tankEmptyCm    = prefs.getFloat("tankEmp", DEFAULT_TANK_EMPTY_CM);
  cfg.waterLowPct    = prefs.getFloat("watLow", DEFAULT_WATER_LOW_PCT);
  cfg.waterHighPct   = prefs.getFloat("watHigh", DEFAULT_WATER_HIGH_PCT);
  cfg.pumpMaxRunSec  = prefs.getUShort("pumpMaxS", DEFAULT_PUMP_MAX_RUN_SEC);

  cfg.lightMornStart = prefs.getUShort("lMornS", DEFAULT_LIGHT_MORN_START);
  cfg.lightMornEnd   = prefs.getUShort("lMornE", DEFAULT_LIGHT_MORN_END);
  cfg.lightEveStart  = prefs.getUShort("lEveS", DEFAULT_LIGHT_EVE_START);
  cfg.lightEveEnd    = prefs.getUShort("lEveE", DEFAULT_LIGHT_EVE_END);

  String savedId  = prefs.getString("devId", DEVICE_ID);
  String savedKey = prefs.getString("apiKey", DEVICE_API_KEY);
  savedId.toCharArray(cfg.deviceId, sizeof(cfg.deviceId));
  savedKey.toCharArray(cfg.apiKey, sizeof(cfg.apiKey));
  prefs.end();

  Serial.printf("[CFG] DeviceID: %s | Mode: %s\n",
                cfg.deviceId, cfg.autoMode ? "AUTO" : "MANUAL");
}

void saveConfig() {
  prefs.begin("banuamanu", false);
  prefs.putBool("autoMode", cfg.autoMode);
  prefs.putFloat("fanTOn", cfg.fanTempOn);
  prefs.putFloat("fanTOff", cfg.fanTempOff);
  prefs.putFloat("fanThiOn", cfg.fanThiOn);
  prefs.putFloat("fanThiOff", cfg.fanThiOff);
  prefs.putFloat("fanRhOn", cfg.fanRhOn);
  prefs.putFloat("fanRhOff", cfg.fanRhOff);

  prefs.putInt("gasWarn", cfg.gasWarnAdc);
  prefs.putInt("gasDang", cfg.gasDangerAdc);
  prefs.putInt("gasSafe", cfg.gasSafeAdc);

  prefs.putFloat("mistTOn", cfg.mistTempOn);
  prefs.putFloat("mistTOff", cfg.mistTempOff);
  prefs.putFloat("mistRh", cfg.mistMaxRh);
  prefs.putUShort("mistOnS", cfg.mistOnSec);
  prefs.putUShort("mistCdS", cfg.mistCooldownS);

  prefs.putFloat("tankFull", cfg.tankFullCm);
  prefs.putFloat("tankEmp", cfg.tankEmptyCm);
  prefs.putFloat("watLow", cfg.waterLowPct);
  prefs.putFloat("watHigh", cfg.waterHighPct);
  prefs.putUShort("pumpMaxS", cfg.pumpMaxRunSec);

  prefs.putUShort("lMornS", cfg.lightMornStart);
  prefs.putUShort("lMornE", cfg.lightMornEnd);
  prefs.putUShort("lEveS", cfg.lightEveStart);
  prefs.putUShort("lEveE", cfg.lightEveEnd);

  prefs.putString("devId", cfg.deviceId);
  prefs.putString("apiKey", cfg.apiKey);
  prefs.end();
  Serial.println("[CFG] Konfigurasi tersimpan ke NVS.");
}
