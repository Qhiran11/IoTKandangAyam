/*
 * ============================================================================
 * MODUL 01 - WATCHDOG, BOOT DIAGNOSTICS, THREAD-SAFE NVS & VALIDASI (v5.0)
 * ============================================================================
 * Menyimpan tepat 48 variabel dinamis di NVS namespace "banuamanu50".
 * ============================================================================
 */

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
  DBG_PRINTF("[WDT] Hardware Watchdog aktif (%d detik, Core 1)\n", ESP_WDT_TIMEOUT_SEC);
}

void recordBootDiagnostics() {
  esp_reset_reason_t r = esp_reset_reason();
  bool abnormal = false;
  const char* reasonStr = "OTHER";
  switch (r) {
    case ESP_RST_POWERON:  reasonStr = "POWERON";  break;
    case ESP_RST_SW:       reasonStr = "SW_RESET"; break;
    case ESP_RST_PANIC:    reasonStr = "PANIC";    abnormal = true; break;
    case ESP_RST_INT_WDT:  reasonStr = "INT_WDT";  abnormal = true; break;
    case ESP_RST_TASK_WDT: reasonStr = "TASK_WDT"; abnormal = true; break;
    case ESP_RST_WDT:      reasonStr = "WDT";      abnormal = true; break;
    case ESP_RST_BROWNOUT: reasonStr = "BROWNOUT"; abnormal = true; break;
    default:               reasonStr = "OTHER";    break;
  }

  strncpy(health.lastResetReason, reasonStr, sizeof(health.lastResetReason) - 1);
  health.lastResetReason[sizeof(health.lastResetReason) - 1] = '\0';

  if (xNvsMutex) xSemaphoreTake(xNvsMutex, portMAX_DELAY);
  prefs.begin("bm5_diag", false);
  health.bootCount        = prefs.getULong("bootCnt", 0) + 1;
  health.abnormalResetCnt = prefs.getULong("abnCnt", 0) + (abnormal ? 1 : 0);
  prefs.putULong("bootCnt", health.bootCount);
  prefs.putULong("abnCnt",  health.abnormalResetCnt);
  prefs.end();
  if (xNvsMutex) xSemaphoreGive(xNvsMutex);

  if (abnormal) health.faultMask |= FAULT_RESET_ABNORMAL;

  DBG_PRINTF("[BOOT] Boot #%lu | Alasan: %s | Abnormal total: %lu\n",
             (unsigned long)health.bootCount,
             health.lastResetReason,
             (unsigned long)health.abnormalResetCnt);
}

// FAILSAFE LAYER 5: Validasi ketat 48 variabel dinamis + permutasi unik R1..R4!
bool sanitizeConfigStruct(CoopConfig& c) {
  bool corrected = false;
  auto clampF = [&](float& v, float lo, float hi) {
    if (isnan(v) || v < lo) { v = lo; corrected = true; }
    else if (v > hi)        { v = hi; corrected = true; }
  };
  auto clampU16 = [&](uint16_t& v, uint16_t lo, uint16_t hi) {
    if (v < lo)      { v = lo; corrected = true; }
    else if (v > hi) { v = hi; corrected = true; }
  };

  // Grup 1 (10): Kalibrasi Tangki Air Minum & Pompa
  if (isnan(c.usMinValidCm) || c.usMinValidCm < 2.0f || c.usMinValidCm > 40.0f) {
    c.usMinValidCm = DEFAULT_US_MIN_VALID_CM; corrected = true;
  }
  if (isnan(c.tankFullCm) || c.tankFullCm < 5.0f || c.tankFullCm > 150.0f) {
    c.tankFullCm = DEFAULT_TANK_FULL_CM; corrected = true;
  }
  if (isnan(c.tankEmptyCm) || c.tankEmptyCm <= c.tankFullCm + 5.0f || c.tankEmptyCm > 200.0f) {
    c.tankEmptyCm = min(200.0f, c.tankFullCm + 30.0f);
    corrected = true;
  }
  clampF(c.waterLowPct, 5.0f, 70.0f);
  clampF(c.waterHighPct, c.waterLowPct + 10.0f, 98.0f);
  clampU16(c.pumpMaxRunSec, 10, 300);
  clampU16(c.pumpDryRunSec, 8, (uint16_t)(c.pumpMaxRunSec - 2));
  if (c.pumpMaxPerHour < 1)  { c.pumpMaxPerHour = 1;  corrected = true; }
  if (c.pumpMaxPerHour > 30) { c.pumpMaxPerHour = 30; corrected = true; }

  // Grup 2 (6): Kipas (Hysteresis wajib: OFF < ON)
  clampF(c.fanTempOn, 20.0f, 40.0f);
  clampF(c.fanTempOff, 18.0f, c.fanTempOn - 0.5f);
  clampF(c.fanThiOn, 65.0f, 85.0f);
  clampF(c.fanThiOff, 60.0f, c.fanThiOn - 1.0f);
  clampF(c.fanRhOn, 60.0f, 95.0f);
  clampF(c.fanRhOff, 45.0f, c.fanRhOn - 2.0f);

  // Grup 3 (5): Misting / Embun
  clampF(c.mistTempOn, 24.0f, 42.0f);
  clampF(c.mistTempOff, 22.0f, c.mistTempOn - 0.5f);
  clampF(c.mistMaxRh, 50.0f, 90.0f);
  clampU16(c.mistOnSec, 3, 45);
  clampU16(c.mistCooldownS, 30, 900);

  // Grup 4 (5): Kalibrasi Offset & Suhu Air
  clampF(c.dhtTempOffset, -5.0f, 5.0f);
  clampF(c.dhtHumOffset, -20.0f, 20.0f);
  clampF(c.waterTempWarnC, 20.0f, 38.0f);

  // Grup 5 (4): Jadwal Lampu Berbasis Waktu (default 18:00 - 22:00) & Zona Waktu
  clampU16(c.lightStartMin, 0, 1439);
  clampU16(c.lightEndMin,   0, 1439);
  if (c.gmtOffsetHr < -12) { c.gmtOffsetHr = -12; corrected = true; }
  if (c.gmtOffsetHr > 14)  { c.gmtOffsetHr = 14;  corrected = true; }

  // Grup 6 (9): Flexible Relay Channel Mapping (wajib 4 angka unik dari 1..4!)
  uint8_t chs[4] = { c.chMist, c.chFan, c.chWater, c.chLight };
  uint8_t seenMask = 0;
  bool chValid = true;
  for (int i = 0; i < 4; i++) {
    if (chs[i] < 1 || chs[i] > 4) { chValid = false; break; }
    uint8_t bit = (uint8_t)(1 << (chs[i] - 1));
    if (seenMask & bit) { chValid = false; break; }
    seenMask |= bit;
  }
  if (!chValid || seenMask != 0x0F) {
    c.chMist  = DEFAULT_CH_MIST;
    c.chFan   = DEFAULT_CH_FAN;
    c.chWater = DEFAULT_CH_WATER;
    c.chLight = DEFAULT_CH_LIGHT;
    corrected = true;
  }

  // Grup 7 (9): Timer AP, Telemetry & Manual Fallback
  clampU16(c.apDurationSec, 30, 600);
  clampU16(c.telemetrySec, 10, 300);
  clampU16(c.manualTimeoutMin, 0, 240);

  if (strlen(c.apiUrl) < 10) {
    strncpy(c.apiUrl, DEFAULT_API_URL, sizeof(c.apiUrl) - 1);
    c.apiUrl[sizeof(c.apiUrl) - 1] = '\0';
    corrected = true;
  }
  return corrected;
}

bool sanitizeConfig() {
  bool corr = false;
  if (xStateMutex) xSemaphoreTake(xStateMutex, portMAX_DELAY);
  corr = sanitizeConfigStruct(cfg);
  if (xStateMutex) xSemaphoreGive(xStateMutex);
  return corr;
}

void applyFactoryDefaults() {
  CoopConfig def;
  if (xStateMutex) xSemaphoreTake(xStateMutex, portMAX_DELAY);
  // Pertahankan Wi-Fi, Device ID, API URL & API Key agar jaringan tidak putus
  def.cloudEnabled = cfg.cloudEnabled;
  strncpy(def.staSsid,  cfg.staSsid,  sizeof(def.staSsid)  - 1);
  strncpy(def.staPass,  cfg.staPass,  sizeof(def.staPass)  - 1);
  strncpy(def.deviceId, cfg.deviceId, sizeof(def.deviceId) - 1);
  strncpy(def.apiKey,   cfg.apiKey,   sizeof(def.apiKey)   - 1);
  strncpy(def.apiUrl,   cfg.apiUrl,   sizeof(def.apiUrl)   - 1);
  sanitizeConfigStruct(def);
  cfg = def;
  if (xStateMutex) xSemaphoreGive(xStateMutex);

  saveConfig();
}

void loadConfig() {
  CoopConfig tmp;
  if (xNvsMutex) xSemaphoreTake(xNvsMutex, portMAX_DELAY);
  prefs.begin("banuamanu50", true);

  // Grup 1 (10)
  tmp.tankFullCm       = prefs.getFloat("tFull", DEFAULT_TANK_FULL_CM);
  tmp.tankEmptyCm      = prefs.getFloat("tEmp", DEFAULT_TANK_EMPTY_CM);
  tmp.usMinValidCm     = prefs.getFloat("usMin", DEFAULT_US_MIN_VALID_CM);
  tmp.waterLowPct      = prefs.getFloat("wLow", DEFAULT_WATER_LOW_PCT);
  tmp.waterHighPct     = prefs.getFloat("wHigh", DEFAULT_WATER_HIGH_PCT);
  tmp.pumpMaxRunSec    = prefs.getUShort("pMaxS", DEFAULT_PUMP_MAX_RUN_SEC);
  tmp.pumpDryRunSec    = prefs.getUShort("pDryS", DEFAULT_PUMP_DRYRUN_SEC);
  tmp.pumpMaxPerHour   = prefs.getUChar("pMaxHr", DEFAULT_PUMP_MAX_PER_HR);
  tmp.useFloatSwitch   = prefs.getBool("useFlt", DEFAULT_USE_FLOAT_SWITCH);
  tmp.usEnabled        = prefs.getBool("usEn", DEFAULT_US_ENABLED);

  // Grup 2 (6)
  tmp.fanTempOn        = prefs.getFloat("fTOn", DEFAULT_FAN_TEMP_ON);
  tmp.fanTempOff       = prefs.getFloat("fTOff", DEFAULT_FAN_TEMP_OFF);
  tmp.fanThiOn         = prefs.getFloat("fThiOn", DEFAULT_FAN_THI_ON);
  tmp.fanThiOff        = prefs.getFloat("fThiOff", DEFAULT_FAN_THI_OFF);
  tmp.fanRhOn          = prefs.getFloat("fRhOn", DEFAULT_FAN_RH_ON);
  tmp.fanRhOff         = prefs.getFloat("fRhOff", DEFAULT_FAN_RH_OFF);

  // Grup 3 (5)
  tmp.mistTempOn       = prefs.getFloat("mTOn", DEFAULT_MIST_TEMP_ON);
  tmp.mistTempOff      = prefs.getFloat("mTOff", DEFAULT_MIST_TEMP_OFF);
  tmp.mistMaxRh        = prefs.getFloat("mMaxRh", DEFAULT_MIST_MAX_RH);
  tmp.mistOnSec        = prefs.getUShort("mOnS", DEFAULT_MIST_ON_SEC);
  tmp.mistCooldownS    = prefs.getUShort("mCdS", DEFAULT_MIST_COOLDOWN_SEC);

  // Grup 4 (5)
  tmp.dhtTempOffset    = prefs.getFloat("tOff", DEFAULT_DHT_TEMP_OFFSET);
  tmp.dhtHumOffset     = prefs.getFloat("hOff", DEFAULT_DHT_HUM_OFFSET);
  tmp.dht4InsideCoop   = prefs.getBool("d4In", DEFAULT_DHT4_INSIDE_COOP);
  tmp.ds18InCoopAvg    = prefs.getBool("dsAvg", DEFAULT_DS18_IN_COOP_AVG);
  tmp.waterTempWarnC   = prefs.getFloat("wTWarn", DEFAULT_WATER_TEMP_WARN_C);

  // Grup 5 (4)
  tmp.lightEnabled     = prefs.getBool("lEn", DEFAULT_LIGHT_ENABLED);
  tmp.lightStartMin    = prefs.getUShort("lStart", DEFAULT_LIGHT_START_MIN);
  tmp.lightEndMin      = prefs.getUShort("lEnd", DEFAULT_LIGHT_END_MIN);
  tmp.gmtOffsetHr      = prefs.getChar("gmtHr", DEFAULT_GMT_OFFSET_HR);

  // Grup 6 (9)
  tmp.chMist           = prefs.getUChar("chMist", DEFAULT_CH_MIST);
  tmp.chFan            = prefs.getUChar("chFan",  DEFAULT_CH_FAN);
  tmp.chWater          = prefs.getUChar("chWat",  DEFAULT_CH_WATER);
  tmp.chLight          = prefs.getUChar("chLgt",  DEFAULT_CH_LIGHT);
  tmp.invR1            = prefs.getBool("invR1",   DEFAULT_INV_R1);
  tmp.invR2            = prefs.getBool("invR2",   DEFAULT_INV_R2);
  tmp.invR3            = prefs.getBool("invR3",   DEFAULT_INV_R3);
  tmp.invR4            = prefs.getBool("invR4",   DEFAULT_INV_R4);
  tmp.pumpInterlock    = prefs.getBool("pIntlk",  DEFAULT_PUMP_INTERLOCK);

  // Grup 7 (9)
  tmp.manualTimeoutMin = prefs.getUShort("manToMin", DEFAULT_MANUAL_TIMEOUT_MIN);
  tmp.apDurationSec    = prefs.getUShort("apDurS", DEFAULT_AP_DURATION_SEC);
  tmp.telemetrySec     = prefs.getUShort("telS", DEFAULT_TELEMETRY_SEC);
  tmp.cloudEnabled     = prefs.getBool("cldEn", DEFAULT_CLOUD_ENABLED);
  prefs.getString("staSsid", DEFAULT_STA_SSID).toCharArray(tmp.staSsid, sizeof(tmp.staSsid));
  prefs.getString("staPass", DEFAULT_STA_PASS).toCharArray(tmp.staPass, sizeof(tmp.staPass));
  prefs.getString("apiUrl",  DEFAULT_API_URL).toCharArray(tmp.apiUrl, sizeof(tmp.apiUrl));
  prefs.getString("devId",   DEVICE_ID).toCharArray(tmp.deviceId, sizeof(tmp.deviceId));
  prefs.getString("apiKey",  DEVICE_API_KEY).toCharArray(tmp.apiKey, sizeof(tmp.apiKey));
  prefs.end();
  if (xNvsMutex) xSemaphoreGive(xNvsMutex);

  sanitizeConfigStruct(tmp);

  if (xStateMutex) xSemaphoreTake(xStateMutex, portMAX_DELAY);
  cfg = tmp;
  if (xStateMutex) xSemaphoreGive(xStateMutex);

  DBG_PRINTF("[CFG] v5.0 (48 vars) | ID:%s | Lamp:%02u:%02u-%02u:%02u | Map:M=R%u F=R%u W=R%u L=R%u\n",
             tmp.deviceId,
             tmp.lightStartMin / 60, tmp.lightStartMin % 60,
             tmp.lightEndMin / 60,   tmp.lightEndMin % 60,
             tmp.chMist, tmp.chFan, tmp.chWater, tmp.chLight);
}

void saveConfig() {
  CoopConfig snap;
  if (xStateMutex) xSemaphoreTake(xStateMutex, portMAX_DELAY);
  sanitizeConfigStruct(cfg);
  snap = cfg;
  if (xStateMutex) xSemaphoreGive(xStateMutex);

  if (xNvsMutex) xSemaphoreTake(xNvsMutex, portMAX_DELAY);
  prefs.begin("banuamanu50", false);

  // Grup 1 (10)
  prefs.putFloat("tFull",     snap.tankFullCm);
  prefs.putFloat("tEmp",      snap.tankEmptyCm);
  prefs.putFloat("usMin",     snap.usMinValidCm);
  prefs.putFloat("wLow",      snap.waterLowPct);
  prefs.putFloat("wHigh",     snap.waterHighPct);
  prefs.putUShort("pMaxS",    snap.pumpMaxRunSec);
  prefs.putUShort("pDryS",    snap.pumpDryRunSec);
  prefs.putUChar("pMaxHr",    snap.pumpMaxPerHour);
  prefs.putBool("useFlt",     snap.useFloatSwitch);
  prefs.putBool("usEn",       snap.usEnabled);

  // Grup 2 (6)
  prefs.putFloat("fTOn",      snap.fanTempOn);
  prefs.putFloat("fTOff",     snap.fanTempOff);
  prefs.putFloat("fThiOn",    snap.fanThiOn);
  prefs.putFloat("fThiOff",   snap.fanThiOff);
  prefs.putFloat("fRhOn",     snap.fanRhOn);
  prefs.putFloat("fRhOff",    snap.fanRhOff);

  // Grup 3 (5)
  prefs.putFloat("mTOn",      snap.mistTempOn);
  prefs.putFloat("mTOff",     snap.mistTempOff);
  prefs.putFloat("mMaxRh",    snap.mistMaxRh);
  prefs.putUShort("mOnS",     snap.mistOnSec);
  prefs.putUShort("mCdS",     snap.mistCooldownS);

  // Grup 4 (5)
  prefs.putFloat("tOff",      snap.dhtTempOffset);
  prefs.putFloat("hOff",      snap.dhtHumOffset);
  prefs.putBool("d4In",       snap.dht4InsideCoop);
  prefs.putBool("dsAvg",      snap.ds18InCoopAvg);
  prefs.putFloat("wTWarn",    snap.waterTempWarnC);

  // Grup 5 (4)
  prefs.putBool("lEn",        snap.lightEnabled);
  prefs.putUShort("lStart",   snap.lightStartMin);
  prefs.putUShort("lEnd",     snap.lightEndMin);
  prefs.putChar("gmtHr",      snap.gmtOffsetHr);

  // Grup 6 (9)
  prefs.putUChar("chMist",    snap.chMist);
  prefs.putUChar("chFan",     snap.chFan);
  prefs.putUChar("chWat",     snap.chWater);
  prefs.putUChar("chLgt",     snap.chLight);
  prefs.putBool("invR1",      snap.invR1);
  prefs.putBool("invR2",      snap.invR2);
  prefs.putBool("invR3",      snap.invR3);
  prefs.putBool("invR4",      snap.invR4);
  prefs.putBool("pIntlk",     snap.pumpInterlock);

  // Grup 7 (9)
  prefs.putUShort("manToMin", snap.manualTimeoutMin);
  prefs.putUShort("apDurS",   snap.apDurationSec);
  prefs.putUShort("telS",     snap.telemetrySec);
  prefs.putBool("cldEn",      snap.cloudEnabled);
  prefs.putString("staSsid",  snap.staSsid);
  prefs.putString("staPass",  snap.staPass);
  prefs.putString("apiUrl",   snap.apiUrl);
  prefs.putString("devId",    snap.deviceId);
  prefs.putString("apiKey",   snap.apiKey);
  prefs.end();
  if (xNvsMutex) xSemaphoreGive(xNvsMutex);

  DBG_PRINTLN("[CFG] 48 variabel dinamis tersimpan ke NVS (banuamanu50).");
}

void captureSnapshot(SystemSnapshot& snap) {
  if (xStateMutex) xSemaphoreTake(xStateMutex, portMAX_DELAY);
  snap.cfg     = cfg;
  snap.data    = data;
  snap.act     = act;
  snap.health  = health;
  snap.apState = apState;
  snap.clk     = clk;
  if (xStateMutex) xSemaphoreGive(xStateMutex);
}
