/*
 * ============================================================================
 * MODUL 04 — MESIN LOGIKA OTOMATISASI AYAM PETELUR (OFFLINE-FIRST + SAFETY)
 * ============================================================================
 * Mengatur:
 *   - Mode MANUAL (override web tetap dengan proteksi batas durasi & anti-lubér)
 *   - R3: Pompa Air Minum (hysteresis 25%-85%, float switch, dry-run 25s, timeout 60s)
 *   - R2: Kipas Exhaust (staged cooling: suhu / THI / RH / gas dengan hysteresis)
 *   - R1: Penyemprot Embun (Pulse Mode + RH Interlock <75% + pump interlock)
 *   - R4: Lampu Fotoperiod (jadwal pagi & sore berbasis NTP)
 * ============================================================================
 */

void evaluateAutomation() {
  unsigned long now = millis();

  // ---- MODE MANUAL (Override dari web banuamanu.id, proteksi keselamatan tetap aktif!) ----
  if (!cfg.autoMode) {
    act.r1Mist  = cfg.manualR1Mist;
    act.r2Fan   = cfg.manualR2Fan;
    act.r3Water = cfg.manualR3Water;
    act.r4Light = cfg.manualR4Light;

    // Hard safety: tetap hentikan pompa air minum jika penuh/float switch/timeout!
    if (act.r3Water) {
      if (data.floatSwitchFull || (data.waterSensorOk && data.waterPct >= 95.0f)) {
        act.r3Water = false;
        cfg.manualR3Water = false;
      } else {
        if (act.waterPumpStartMs == 0) act.waterPumpStartMs = now;
        if (now - act.waterPumpStartMs >= (unsigned long)cfg.pumpMaxRunSec * 1000UL) {
          act.r3Water = false;
          cfg.manualR3Water = false;
          act.waterPumpFault = true;
          act.waterFaultReason = "MANUAL_TIMEOUT";
        }
      }
    } else {
      act.waterPumpStartMs = 0;
    }

    // Hard safety: batasi misting manual maksimal 30 detik agar tidak membanjiri kandang
    if (act.r1Mist) {
      if (act.mistStateStartMs == 0) act.mistStateStartMs = now;
      if (now - act.mistStateStartMs >= 30000UL) {
        act.r1Mist = false;
        cfg.manualR1Mist = false;
        act.mistStateStartMs = 0;
      }
    } else {
      act.mistStateStartMs = 0;
    }
    return;
  }

  // ---- MODE AUTO ----

  // 1. KONTROL POMPA AIR MINUM (R3) — Prioritas Kesejahteraan Ayam + Anti-Banjir + Anti-Kering
  if (act.waterPumpFault) {
    act.r3Water = false;
    act.waterPumpStartMs = 0;
  } else if (data.floatSwitchFull) {
    act.r3Water = false;
    act.waterPumpStartMs = 0;
  } else if (!data.waterSensorOk) {
    // Jika sensor ultrasonik rusak/terputus, jangan nyalakan pompa secara buta!
    act.r3Water = false;
    act.waterPumpStartMs = 0;
  } else {
    if (!act.r3Water && data.waterPct <= cfg.waterLowPct) {
      act.r3Water = true;
      act.waterPumpStartMs = now;
      act.waterStartPct = data.waterPct;
      Serial.printf("[AIR] Level %.1f%% <= %.1f%% -> Pompa Minum ON\n",
                    data.waterPct, cfg.waterLowPct);
    } else if (act.r3Water) {
      unsigned long elapsedMs = now - act.waterPumpStartMs;
      if (data.waterPct >= cfg.waterHighPct) {
        act.r3Water = false;
        act.waterPumpStartMs = 0;
        Serial.printf("[AIR] Level %.1f%% >= %.1f%% -> Pompa Minum OFF (Penuh)\n",
                      data.waterPct, cfg.waterHighPct);
      } else if (elapsedMs >= (unsigned long)cfg.pumpMaxRunSec * 1000UL) {
        act.r3Water = false;
        act.waterPumpStartMs = 0;
        act.waterPumpFault = true;
        act.waterFaultReason = "MAX_RUNTIME_TIMEOUT";
        Serial.println("[AIR][DARURAT] Timeout pompa tercapai! Pompa dikunci OFF (cek tandon sumber/selang).");
      } else if (elapsedMs >= 25000UL && (data.waterPct - act.waterStartPct) < 2.0f) {
        // Deteksi pompa kering / selang lepas: 25 detik menyala tapi air tidak naik >= 2%
        act.r3Water = false;
        act.waterPumpStartMs = 0;
        act.waterPumpFault = true;
        act.waterFaultReason = "NO_LEVEL_RISE_DRY_RUN";
        Serial.println("[AIR][DARURAT] Air tidak naik setelah 25 detik! Pompa dikunci OFF (Dry-Run).");
      }
    }
  }

  // 2. KONTROL KIPAS EXHAUST (R2) — Staged Cooling + Buang Amonia + Buang Lembap
  bool needFanOn = false;
  bool canFanOff = true;

  if (!isnan(data.tempCoopAvg)) {
    if (data.tempCoopAvg >= cfg.fanTempOn) needFanOn = true;
    if (data.tempCoopAvg > cfg.fanTempOff) canFanOff = false;
  } else {
    // Jika semua sensor suhu mati total, nyalakan kipas demi keselamatan ayam!
    needFanOn = true;
    canFanOff = false;
  }

  if (!isnan(data.thi)) {
    if (data.thi >= cfg.fanThiOn) needFanOn = true;
    if (data.thi > cfg.fanThiOff) canFanOff = false;
  }

  if (data.dhtOk) {
    if (data.dhtHum >= cfg.fanRhOn) needFanOn = true;
    if (data.dhtHum > cfg.fanRhOff) canFanOff = false;
  }

  if (!data.gasPreheating) {
    if (data.gasAdcEma >= cfg.gasWarnAdc) needFanOn = true;
    if (data.gasAdcEma > cfg.gasSafeAdc)  canFanOff = false;
  }

  if (needFanOn) {
    act.r2Fan = true;
  } else if (canFanOff) {
    act.r2Fan = false;
  }

  // 3. KONTROL PENYEMPROT EMBUN / MISTING (R1) — Pulse Mode + RH Interlock + Pump Interlock
  bool tempHotForMist = (!isnan(data.tempCoopAvg) && data.tempCoopAvg >= cfg.mistTempOn);
  bool tempCoolEnough = (!isnan(data.tempCoopAvg) && data.tempCoopAvg <= cfg.mistTempOff);
  bool rhAllowsMist   = (data.dhtOk && data.dhtHum < cfg.mistMaxRh);
  bool rhTooHumid     = (!data.dhtOk || data.dhtHum >= (cfg.mistMaxRh + 1.0f));

  if (act.r1Mist) {
    unsigned long onElapsed = now - act.mistStateStartMs;
    // Matikan jika durasi pulsa selesai, terlalu lembap, sudah dingin, atau pompa air minum butuh daya
    if (onElapsed >= (unsigned long)cfg.mistOnSec * 1000UL ||
        rhTooHumid || tempCoolEnough || act.r3Water) {
      act.r1Mist = false;
      act.mistInCooldown = true;
      act.mistStateStartMs = now;
      Serial.println("[MIST] Siklus semprot selesai -> Masuk jeda penguapan.");
    }
  } else {
    if (act.mistInCooldown) {
      if (now - act.mistStateStartMs >= (unsigned long)cfg.mistCooldownS * 1000UL) {
        act.mistInCooldown = false;
      }
    }

    // Nyalakan pulsa baru hanya jika semua syarat aman terpenuhi!
    if (!act.mistInCooldown && tempHotForMist && rhAllowsMist && !act.r3Water) {
      act.r1Mist = true;
      act.r2Fan  = true; // Kipas wajib menyala agar embun tersebar & menguap merata!
      act.mistStateStartMs = now;
      Serial.printf("[MIST] Suhu %.1fC & RH %.1f%% -> Semprot Embun ON (%u dtk)\n",
                    data.tempCoopAvg, data.dhtHum, cfg.mistOnSec);
    }
  }

  // 4. KONTROL LAMPU FOTOPERIOD AYAM PETELUR (R4) — Berbasis Jam NTP
  int mins = 0;
  if (getCurrentMinutesOfDay(mins)) {
    bool inMorning = (mins >= cfg.lightMornStart && mins < cfg.lightMornEnd);
    bool inEvening = (mins >= cfg.lightEveStart  && mins < cfg.lightEveEnd);
    act.r4Light = (inMorning || inEvening);
  } else {
    // Jika belum sinkron NTP (booting offline tanpa RTC), biarkan OFF agar tidak menyala 24 jam
    act.r4Light = false;
  }
}
