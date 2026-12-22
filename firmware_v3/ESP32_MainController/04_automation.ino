/*
 * ============================================================================
 * MODUL 04 - MESIN LOGIKA OTOMATISASI AYAM PETELUR (OFFLINE-FIRST + SAFETY)
 * ============================================================================
 */

void evaluateAutomation() {
  unsigned long now = millis();

  // ---- MODE MANUAL (Proteksi anti-banjir & batas durasi tetap aktif!) ----
  if (!cfg.autoMode) {
    act.r1Mist  = cfg.manualR1Mist;
    act.r2Fan   = cfg.manualR2Fan;
    act.r3Water = cfg.manualR3Water;
    act.r4Light = cfg.manualR4Light;

    if (act.r3Water) {
      if (data.floatSwitchFull || (data.waterSensorOk && data.waterPct >= 95.0f)) {
        act.r3Water = false; cfg.manualR3Water = false;
      } else {
        if (act.waterPumpStartMs == 0) act.waterPumpStartMs = now;
        if (now - act.waterPumpStartMs >= (unsigned long)cfg.pumpMaxRunSec * 1000UL) {
          act.r3Water = false; cfg.manualR3Water = false;
          act.waterPumpFault = true; act.waterFaultReason = "MANUAL_TIMEOUT";
        }
      }
    } else {
      act.waterPumpStartMs = 0;
    }

    if (act.r1Mist) {
      if (act.mistStateStartMs == 0) act.mistStateStartMs = now;
      if (now - act.mistStateStartMs >= 30000UL) {
        act.r1Mist = false; cfg.manualR1Mist = false; act.mistStateStartMs = 0;
      }
    } else {
      act.mistStateStartMs = 0;
    }
    return;
  }

  // ---- MODE AUTO ----

  // 1. POMPA AIR MINUM (R3) - Ultrasonik Median + Hysteresis + Anti-Dry-Run
  if (act.waterPumpFault || data.floatSwitchFull || !data.waterSensorOk) {
    act.r3Water = false;
    act.waterPumpStartMs = 0;
  } else {
    if (!act.r3Water && data.waterPct <= cfg.waterLowPct) {
      act.r3Water = true;
      act.waterPumpStartMs = now;
      act.waterStartPct = data.waterPct;
      DBG_PRINTF("[AUTO-AIR] Level %.1f%% <= %.1f%% -> Pompa Minum ON\n",
                 data.waterPct, cfg.waterLowPct);
    } else if (act.r3Water) {
      unsigned long elapsed = now - act.waterPumpStartMs;
      if (data.waterPct >= cfg.waterHighPct) {
        act.r3Water = false;
        act.waterPumpStartMs = 0;
        DBG_PRINTF("[AUTO-AIR] Level %.1f%% >= %.1f%% -> Pompa Minum OFF\n",
                   data.waterPct, cfg.waterHighPct);
      } else if (elapsed >= (unsigned long)cfg.pumpMaxRunSec * 1000UL) {
        act.r3Water = false; act.waterPumpStartMs = 0;
        act.waterPumpFault = true; act.waterFaultReason = "MAX_RUNTIME_TIMEOUT";
        DBG_PRINTLN("[AUTO-AIR][FAULT] Timeout pompa! Dikunci OFF.");
      } else if (elapsed >= 25000UL && (data.waterPct - act.waterStartPct) < 2.0f) {
        act.r3Water = false; act.waterPumpStartMs = 0;
        act.waterPumpFault = true; act.waterFaultReason = "NO_LEVEL_RISE_DRY_RUN";
        DBG_PRINTLN("[AUTO-AIR][FAULT] Air tidak naik 25 dtk (Dry-Run)! Dikunci OFF.");
      }
    }
  }

  // 2. KIPAS EXHAUST (R2) - Staged Cooling + Amonia + Kelembapan 4 Zona
  bool needFanOn = false;
  bool canFanOff = true;

  if (!isnan(data.tempCoopAvg)) {
    if (data.tempCoopAvg >= cfg.fanTempOn) needFanOn = true;
    if (data.tempCoopAvg > cfg.fanTempOff) canFanOff = false;
  } else {
    needFanOn = true; canFanOff = false;
  }
  if (!isnan(data.thi)) {
    if (data.thi >= cfg.fanThiOn) needFanOn = true;
    if (data.thi > cfg.fanThiOff) canFanOff = false;
  }
  if (data.anyHumOk) {
    if (data.humCoopAvg >= cfg.fanRhOn) needFanOn = true;
    if (data.humCoopAvg > cfg.fanRhOff) canFanOff = false;
  }
  if (!data.gasPreheating) {
    if (data.gasAdcEma >= cfg.gasWarnAdc) needFanOn = true;
    if (data.gasAdcEma > cfg.gasSafeAdc)  canFanOff = false;
  }

  if (needFanOn)      act.r2Fan = true;
  else if (canFanOff) act.r2Fan = false;

  // 3. PENYEMPROT EMBUN / MISTING (R1) - Pulse Mode + RH Interlock + Pump Interlock
  bool tempHotForMist = (!isnan(data.tempCoopAvg) && data.tempCoopAvg >= cfg.mistTempOn);
  bool tempCoolEnough = (!isnan(data.tempCoopAvg) && data.tempCoopAvg <= cfg.mistTempOff);
  bool rhAllowsMist   = (data.anyHumOk && data.humCoopAvg < cfg.mistMaxRh);
  bool rhTooHumid     = (!data.anyHumOk || data.humCoopAvg >= (cfg.mistMaxRh + 1.0f));

  if (act.r1Mist) {
    unsigned long onElapsed = now - act.mistStateStartMs;
    if (onElapsed >= (unsigned long)cfg.mistOnSec * 1000UL ||
        rhTooHumid || tempCoolEnough || act.r3Water) {
      act.r1Mist = false;
      act.mistInCooldown = true;
      act.mistStateStartMs = now;
      DBG_PRINTLN("[AUTO-MIST] Siklus semprot selesai -> jeda penguapan.");
    }
  } else {
    if (act.mistInCooldown && (now - act.mistStateStartMs >= (unsigned long)cfg.mistCooldownS * 1000UL)) {
      act.mistInCooldown = false;
    }
    if (!act.mistInCooldown && tempHotForMist && rhAllowsMist && !act.r3Water) {
      act.r1Mist = true;
      act.r2Fan  = true; // Kipas wajib ON saat misting
      act.mistStateStartMs = now;
      DBG_PRINTF("[AUTO-MIST] T=%.1fC RH=%.1f%% -> Embun ON (%u dtk)\n",
                 data.tempCoopAvg, data.humCoopAvg, cfg.mistOnSec);
    }
  }

  // 4. LAMPU FOTOPERIOD AYAM PETELUR (R4) - Berbasis NTP
  int mins = 0;
  if (getCurrentMinutesOfDay(mins)) {
    bool inMorning = (mins >= cfg.lightMornStart && mins < cfg.lightMornEnd);
    bool inEvening = (mins >= cfg.lightEveStart  && mins < cfg.lightEveEnd);
    act.r4Light = (inMorning || inEvening);
  } else {
    act.r4Light = false;
  }
}
