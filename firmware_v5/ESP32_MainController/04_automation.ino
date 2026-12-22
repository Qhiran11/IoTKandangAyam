/*
 * ============================================================================
 * MODUL 04 - OTOMATISASI AYAM PETELUR + LAMPU 18:00-22:00 + FAILSAFE (v5.0)
 * ============================================================================
 * Dipanggil dari Core 1 dengan xStateMutex SUDAH dipegang!
 * Perubahan v5.0:
 *   - Sensor Gas MQ dihapus sepenuhnya.
 *   - Lampu (R4) dikontrol 100% BERDASARKAN WAKTU: default 18:00 - 22:00,
 *     sisanya MATI (mendukung rentang lewat tengah malam bila diubah di HP).
 *   - Pump Interlock (R1 Mist vs R3 Pompa Air) kini dapat diatur lewat variabel
 *     cfg.pumpInterlock dan mencatat pesan jelas ke act.lastNotice bila aktif.
 * ============================================================================
 */

static bool canSwitchWithAntiChatter(uint8_t idx, bool currentVal, bool desiredVal, bool urgent) {
  if (currentVal == desiredVal) return currentVal;
  unsigned long now = millis();
  if (urgent || act.relayChangedMs[idx] == 0 || (now - act.relayChangedMs[idx] >= MIN_RELAY_HOLD_MS)) {
    act.relayChangedMs[idx] = now;
    return desiredVal;
  }
  return currentVal;
}

static void setWaterFaultLocked(const char* reason) {
  act.waterPumpFault = true;
  strncpy(act.waterFaultReason, reason, sizeof(act.waterFaultReason) - 1);
  act.waterFaultReason[sizeof(act.waterFaultReason) - 1] = '\0';
}

// Helper bebas-Mutex (karena dipanggil saat xStateMutex sudah dipegang!)
static bool getLocalMinutesLocked(int& minutesOut) {
  if (!clk.synced) return false;
  time_t nowUtc = time(NULL);
  if (nowUtc < 1700000000L) return false;
  time_t localTs = nowUtc + ((long)cfg.gmtOffsetHr * 3600L);
  struct tm ti;
  gmtime_r(&localTs, &ti);
  minutesOut = (ti.tm_hour * 60) + ti.tm_min;
  return true;
}

void evaluateAutomationLocked() {
  unsigned long now = millis();

  if (now - act.pumpHourWindowStart >= 3600000UL) {
    act.pumpHourWindowStart = now;
    act.pumpCyclesThisHour  = 0;
  }

  // Fallback cadangan bila mode MANUAL idle lama (misal via STA banuamanu.local)
  if (!cfg.autoMode && cfg.manualTimeoutMin > 0) {
    if (now - act.manualActivityMs >= (unsigned long)cfg.manualTimeoutMin * 60000UL) {
      cfg.autoMode      = true;
      cfg.manualR1Mist  = false;
      cfg.manualR2Fan   = false;
      cfg.manualR3Water = false;
      cfg.manualR4Light = false;
      for (int i = 0; i < 4; i++) act.relayChangedMs[i] = 0;
      snprintf(act.lastNotice, sizeof(act.lastNotice), "Manual idle >%u mnt -> AUTO", cfg.manualTimeoutMin);
      DBG_PRINTF("[FAILSAFE] Mode MANUAL idle >%u mnt -> otomatis kembali ke AUTO!\n",
                 cfg.manualTimeoutMin);
    }
  }

  // ---- MODE MANUAL (Hanya sementara selama terhubung ke Localhost!) ----
  if (!cfg.autoMode) {
    act.r1Mist  = cfg.manualR1Mist;
    act.r2Fan   = cfg.manualR2Fan;
    act.r3Water = cfg.manualR3Water;
    act.r4Light = cfg.manualR4Light;

    if (cfg.pumpInterlock && act.r1Mist && act.r3Water) {
      act.r1Mist       = false;
      cfg.manualR1Mist = false;
      strncpy(act.lastNotice, "Interlock: Embun OFF saat Pompa Air ON", sizeof(act.lastNotice) - 1);
    }

    if (act.r3Water) {
      if (data.floatSwitchFull || (data.waterSensorOk && data.waterPct >= 95.0f)) {
        act.r3Water = false; cfg.manualR3Water = false;
        strncpy(act.lastNotice, "Tangki sudah penuh (>=95%/Float)", sizeof(act.lastNotice) - 1);
      } else {
        if (act.waterPumpStartMs == 0) act.waterPumpStartMs = now;
        if (now - act.waterPumpStartMs >= (unsigned long)cfg.pumpMaxRunSec * 1000UL) {
          act.r3Water = false; cfg.manualR3Water = false;
          setWaterFaultLocked("MANUAL_TIMEOUT");
        }
      }
    } else {
      act.waterPumpStartMs = 0;
    }

    if (act.r1Mist) {
      if (act.mistStateStartMs == 0) act.mistStateStartMs = now;
      if (now - act.mistStateStartMs >= 30000UL) {
        act.r1Mist = false; cfg.manualR1Mist = false; act.mistStateStartMs = 0;
        strncpy(act.lastNotice, "Batas aman Manual Embun (30 dtk)", sizeof(act.lastNotice) - 1);
      }
    } else {
      act.mistStateStartMs = 0;
    }
    return;
  }

  // ---- MODE AUTO ----

  // 1. POMPA AIR MINUM - Hysteresis + Float + Dry-Run + Timeout + Anti-Bocor Pipa
  if (!cfg.usEnabled || act.waterPumpFault || data.floatSwitchFull || !data.waterSensorOk) {
    act.r3Water = false;
    act.waterPumpStartMs = 0;
  } else {
    if (!act.r3Water && data.waterPct <= cfg.waterLowPct) {
      if (act.pumpCyclesThisHour >= cfg.pumpMaxPerHour) {
        setWaterFaultLocked("LEAK_SUSPECTED_MAX_CYCLES");
        DBG_PRINTLN("[FAILSAFE][AIR] Siklus isi/jam berlebih! Curiga kebocoran -> Pompa dikunci OFF.");
      } else {
        act.r3Water           = true;
        act.waterPumpStartMs  = now;
        act.waterStartPct     = data.waterPct;
        act.pumpCyclesThisHour++;
        act.relayChangedMs[2] = now;
        DBG_PRINTF("[AUTO-AIR] Level %.1f%% <= %.1f%% -> Pompa ON (siklus #%u/jam)\n",
                   data.waterPct, cfg.waterLowPct, act.pumpCyclesThisHour);
      }
    } else if (act.r3Water) {
      unsigned long elapsed = now - act.waterPumpStartMs;
      if (data.waterPct >= cfg.waterHighPct) {
        act.r3Water = false; act.waterPumpStartMs = 0; act.relayChangedMs[2] = now;
        DBG_PRINTF("[AUTO-AIR] Penuh (%.1f%%) -> Pompa OFF\n", data.waterPct);
      } else if (elapsed >= (unsigned long)cfg.pumpMaxRunSec * 1000UL) {
        act.r3Water = false; act.waterPumpStartMs = 0;
        setWaterFaultLocked("MAX_RUNTIME_TIMEOUT");
        DBG_PRINTLN("[FAILSAFE][AIR] Max runtime tercapai -> Pompa dikunci OFF!");
      } else if (elapsed >= (unsigned long)cfg.pumpDryRunSec * 1000UL &&
                 (data.waterPct - act.waterStartPct) < 2.0f) {
        act.r3Water = false; act.waterPumpStartMs = 0;
        setWaterFaultLocked("NO_LEVEL_RISE_DRY_RUN");
        DBG_PRINTLN("[FAILSAFE][AIR] Air tidak naik (Dry-Run) -> Pompa dikunci OFF!");
      }
    }
  }

  // 2. KIPAS EXHAUST - Suhu / THI / RH + Safe-State Degradation + Anti-Chatter
  bool needFanOn = false;
  bool canFanOff = true;
  bool fanUrgent = false;

  if (!isnan(data.tempCoopAvg)) {
    if (data.tempCoopAvg >= cfg.fanTempOn)  needFanOn = true;
    if (data.tempCoopAvg > cfg.fanTempOff)  canFanOff = false;
    if (data.tempCoopAvg >= 31.5f)          fanUrgent = true;
  } else {
    // SAFE-STATE DEGRADATION: Semua sensor suhu hilang total -> PAKSA KIPAS ON!
    needFanOn = true;
    canFanOff = false;
    fanUrgent = true;
  }

  if (!isnan(data.thi)) {
    if (data.thi >= cfg.fanThiOn)  needFanOn = true;
    if (data.thi > cfg.fanThiOff)  canFanOff = false;
    if (data.thi >= 78.0f)         fanUrgent = true;
  }

  if (data.anyHumOk) {
    if (data.humCoopAvg >= cfg.fanRhOn) needFanOn = true;
    if (data.humCoopAvg > cfg.fanRhOff) canFanOff = false;
  }

  bool desiredFan = act.r2Fan;
  if (needFanOn)      desiredFan = true;
  else if (canFanOff) desiredFan = false;
  act.r2Fan = canSwitchWithAntiChatter(1, act.r2Fan, desiredFan, fanUrgent);

  // 3. PENYEMPROT EMBUN / MISTING - Pulse Mode + RH Interlock + Pump Interlock
  bool tempHotForMist = (!isnan(data.tempCoopAvg) && data.tempCoopAvg >= cfg.mistTempOn);
  bool tempCoolEnough = (!isnan(data.tempCoopAvg) && data.tempCoopAvg <= cfg.mistTempOff);
  bool rhAllowsMist   = (data.anyHumOk && data.humCoopAvg < cfg.mistMaxRh);
  bool rhTooHumid     = (!data.anyHumOk || data.humCoopAvg >= (cfg.mistMaxRh + 1.0f));
  bool blockedByPump  = (cfg.pumpInterlock && act.r3Water);

  if (act.r1Mist) {
    unsigned long onElapsed = now - act.mistStateStartMs;
    if (onElapsed >= (unsigned long)cfg.mistOnSec * 1000UL ||
        rhTooHumid || tempCoolEnough || blockedByPump) {
      act.r1Mist            = false;
      act.mistInCooldown    = true;
      act.mistStateStartMs  = now;
      act.relayChangedMs[0] = now;
    }
  } else {
    if (act.mistInCooldown && (now - act.mistStateStartMs >= (unsigned long)cfg.mistCooldownS * 1000UL)) {
      act.mistInCooldown = false;
    }
    if (!act.mistInCooldown && tempHotForMist && rhAllowsMist && !blockedByPump) {
      act.r1Mist            = true;
      act.r2Fan             = true; // Kipas ikut menyala saat embun disemprot
      act.mistStateStartMs  = now;
      act.relayChangedMs[0] = now;
      act.relayChangedMs[1] = now;
    }
  }

  // 4. LAMPU KANDANG - 100% BERBASIS WAKTU (DEFAULT 18:00 - 22:00, SISANYA MATI!)
  bool desiredLight = false;
  if (cfg.lightEnabled) {
    int mins = 0;
    if (getLocalMinutesLocked(mins)) {
      if (cfg.lightStartMin < cfg.lightEndMin) {
        // Rentang normal dalam hari yang sama (mis. 18:00 - 22:00)
        desiredLight = (mins >= cfg.lightStartMin && mins < cfg.lightEndMin);
      } else if (cfg.lightStartMin > cfg.lightEndMin) {
        // Rentang melintasi tengah malam (mis. 18:00 - 05:00)
        desiredLight = (mins >= cfg.lightStartMin || mins < cfg.lightEndMin);
      }
    }
  }
  act.r4Light = canSwitchWithAntiChatter(3, act.r4Light, desiredLight, false);
}
