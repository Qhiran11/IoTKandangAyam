#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>BanuaManu Coop v4.1 RTOS</title>
<style>
:root{
  --bg:#0b1220;--card:#131d31;--card2:#0f172a;--line:#24324d;
  --txt:#e5eefc;--mut:#94a3b8;--pri:#10b981;--warn:#f59e0b;--err:#ef4444;--info:#38bdf8;
}
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--txt);padding:10px;padding-bottom:64px;font-size:14px;line-height:1.4}
.wrap{max-width:740px;margin:0 auto}
header{display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;padding:12px;background:var(--card);border:1px solid var(--line);border-radius:14px;margin-bottom:10px}
.brand h1{font-size:16px;color:#fff;display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.brand small{color:var(--mut);font-size:11px}
.badges{display:flex;gap:5px;flex-wrap:wrap}
.pill{padding:4px 9px;border-radius:999px;font-size:11px;font-weight:700;background:#1e293b;color:var(--mut);border:1px solid var(--line)}
.pill.ok{background:rgba(16,185,129,.15);color:#34d399;border-color:rgba(16,185,129,.4)}
.pill.warn{background:rgba(245,158,11,.15);color:#fbbf24;border-color:rgba(245,158,11,.4)}
.pill.err{background:rgba(239,68,68,.18);color:#f87171;border-color:rgba(239,68,68,.5)}
.apbar{display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;padding:9px 12px;border-radius:12px;background:rgba(56,189,248,.12);border:1px solid rgba(56,189,248,.35);margin-bottom:10px;font-size:12px}
.apbar strong{color:#7dd3fc}
.ap-btns{display:flex;gap:6px}
.faultbar{display:none;padding:10px 12px;border-radius:12px;margin-bottom:10px;font-size:12px}
.faultbar.warn{display:block;background:rgba(245,158,11,.14);border:1px solid rgba(245,158,11,.45);color:#fde68a}
.faultbar.crit{display:block;background:rgba(239,68,68,.18);border:1px solid rgba(239,68,68,.55);color:#fecaca}
.tabs{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-bottom:10px}
.tab{padding:10px 6px;border-radius:11px;border:1px solid var(--line);background:var(--card);color:var(--mut);font-weight:700;font-size:13px;cursor:pointer;text-align:center}
.tab.active{background:var(--pri);color:#042f2e;border-color:var(--pri)}
.pane{display:none}
.pane.active{display:block}
.refbar{display:flex;justify-content:space-between;align-items:center;gap:6px;flex-wrap:wrap;background:var(--card);border:1px solid var(--line);border-radius:12px;padding:8px 10px;margin-bottom:10px;font-size:12px}
.holdbtn{user-select:none;-webkit-user-select:none;touch-action:none;background:rgba(16,185,129,.18);border-color:#10b981;color:#6ee7b7}
.holdbtn.holding{background:var(--pri);color:#042f2e}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:12px;margin-bottom:10px}
.card h2{font-size:14px;color:#fff;margin-bottom:8px;display:flex;justify-content:space-between;align-items:center;gap:6px;flex-wrap:wrap}
.kpis{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
@media(min-width:540px){.kpis{grid-template-columns:repeat(4,1fr)}}
.kpi{background:var(--card2);border:1px solid var(--line);border-radius:10px;padding:10px}
.kpi .lbl{font-size:11px;color:var(--mut)}
.kpi .val{font-size:20px;font-weight:800;margin-top:2px;color:#fff}
.kpi .sub{font-size:11px;color:var(--mut);margin-top:2px}
.grid2{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
@media(max-width:440px){.grid2.formgrid{grid-template-columns:1fr}}
.zbox{background:var(--card2);border:1px solid var(--line);border-radius:10px;padding:9px}
.zbox.bad{border-color:rgba(239,68,68,.55);background:rgba(239,68,68,.08)}
.zbox .zt{font-size:11px;color:var(--mut);display:flex;justify-content:space-between}
.zbox .zv{font-size:16px;font-weight:700;margin-top:3px}
.barwrap{height:14px;background:#0b1220;border:1px solid var(--line);border-radius:999px;overflow:hidden;margin:8px 0}
.barfill{height:100%;background:linear-gradient(90deg,#0284c7,#38bdf8);width:0%;transition:width .35s}
.rgrid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin-top:8px}
.rbtn{padding:11px 8px;border-radius:11px;border:1px solid var(--line);background:var(--card2);color:var(--txt);font-weight:700;cursor:pointer;text-align:left;display:flex;justify-content:space-between;align-items:center}
.rbtn.on{background:rgba(16,185,129,.18);border-color:#10b981;color:#6ee7b7}
.rbtn:disabled{opacity:.65;cursor:not-allowed}
button,.btn{font-family:inherit;font-weight:700;border-radius:9px;border:1px solid var(--line);padding:8px 12px;cursor:pointer;font-size:12px;background:#1e293b;color:#fff}
.btn-pri{background:var(--pri);color:#042f2e;border-color:var(--pri);width:100%;padding:12px;font-size:14px;margin-top:6px}
.btn-warn{background:rgba(245,158,11,.2);border-color:#f59e0b;color:#fde68a}
.btn-err{background:rgba(239,68,68,.2);border-color:#ef4444;color:#fecaca}
.btn-sm{padding:5px 9px;font-size:11px}
details.grp{background:var(--card);border:1px solid var(--line);border-radius:13px;margin-bottom:9px;overflow:hidden}
details.grp summary{padding:11px 12px;font-weight:700;cursor:pointer;list-style:none;display:flex;justify-content:space-between;align-items:center;background:#162238}
details.grp summary::after{content:"+";color:var(--pri);font-size:16px}
details.grp[open] summary::after{content:"-"}
.grp-body{padding:11px 12px;border-top:1px solid var(--line)}
.fld{margin-bottom:8px}
.fld label{display:block;font-size:11px;color:var(--mut);margin-bottom:3px}
.fld input[type=number],.fld input[type=text],.fld input[type=password],.fld input[type=time],.fld select{
  width:100%;padding:8px 9px;border-radius:8px;border:1px solid var(--line);background:var(--card2);color:#fff;font-size:13px
}
.chk{display:flex;align-items:center;gap:8px;padding:7px 9px;background:var(--card2);border:1px solid var(--line);border-radius:8px;margin-bottom:8px;font-size:12px;cursor:pointer}
.chk input{width:16px;height:16px;accent-color:var(--pri)}
.hint{font-size:11px;color:var(--mut);margin-top:4px}
.warnbox{background:rgba(245,158,11,.12);border:1px solid rgba(245,158,11,.4);color:#fde68a;border-radius:9px;padding:8px 10px;font-size:11px;margin-bottom:8px}
.toast{position:fixed;left:50%;bottom:14px;transform:translateX(-50%);background:#0f172a;border:1px solid var(--pri);color:#fff;padding:10px 16px;border-radius:999px;font-size:12px;font-weight:700;display:none;z-index:99;box-shadow:0 8px 24px rgba(0,0,0,.5)}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="brand">
      <h1>BanuaManu Coop <span class="pill ok">v4.1 RTOS</span></h1>
      <small id="subInfo">Memuat data sensor...</small>
    </div>
    <div class="badges">
      <span id="bLive" class="pill">SYNC</span>
      <span id="bArd" class="pill">ARD</span>
      <span id="bMode" class="pill">AUTO</span>
    </div>
  </header>

  <div id="apBar" class="apbar" style="display:none">
    <div><strong>Smart Localhost:</strong> Mati dlm <strong id="apRem">--</strong> dtk jika idle (reset otomatis saat klik/ketik)</div>
    <div class="ap-btns">
      <button class="btn btn-sm" onclick="apAct('extend')">+1 Menit</button>
      <button class="btn btn-sm btn-err" onclick="apAct('off')">Matikan AP</button>
    </div>
  </div>

  <div id="faultBar" class="faultbar">
    <div style="display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap">
      <div><strong id="faultTitle">PERINGATAN SISTEM</strong><div id="faultText"></div></div>
      <button class="btn btn-sm btn-warn" onclick="resetFaults()">Reset Fault</button>
    </div>
  </div>

  <div class="tabs">
    <button class="tab active" onclick="openTab('tMon',this)">Monitor</button>
    <button class="tab" onclick="openTab('tCfg',this)">Variabel Kontrol</button>
    <button class="tab" onclick="openTab('tNet',this)">Jaringan &amp; Web</button>
  </div>

  <!-- TAB 1: MONITOR -->
  <section id="tMon" class="pane active">
    <div class="refbar">
      <div>Mode Baca Web: <strong id="refLbl">Auto (3 dtk)</strong></div>
      <div style="display:flex;gap:5px;flex-wrap:wrap">
        <button id="btnRefMode" class="btn btn-sm" onclick="toggleRefreshMode()">Mode Hemat</button>
        <button class="btn btn-sm" onclick="pollLive(true)">Baca Sekarang</button>
        <button id="btnHold" class="btn btn-sm holdbtn">Tahan: Pantau Cepat</button>
      </div>
    </div>

    <div class="card">
      <h2>Ringkasan Iklim Kandang <span id="bTherm" class="pill">INIT</span></h2>
      <div class="kpis">
        <div class="kpi"><div class="lbl">Suhu Rata-rata</div><div class="val" id="kTavg">--</div><div class="sub">Max: <span id="kTmax">--</span> | dT: <span id="kTdlt">--</span></div></div>
        <div class="kpi"><div class="lbl">Kelembapan</div><div class="val" id="kHavg">--</div><div class="sub">Max: <span id="kHmax">--</span></div></div>
        <div class="kpi"><div class="lbl">Indeks THI</div><div class="val" id="kThi">--</div><div class="sub">Target &lt; 72</div></div>
        <div class="kpi"><div class="lbl">Air Minum (D4)</div><div class="val" id="kDs">--</div><div class="sub" id="kDsSub">Probe Waterproof</div></div>
      </div>
    </div>

    <div class="card">
      <h2>4x Sensor DHT22 (D33, D18, D19, D21)</h2>
      <div class="grid2" id="dhtGrid"></div>
    </div>

    <div class="card">
      <h2>Tangki Air Minum (D25/D26 &amp; Float D27) <span id="bWater" class="pill">OK</span></h2>
      <div style="display:flex;justify-content:space-between;font-size:13px">
        <span id="wPctTxt">Level: --%</span>
        <span id="wDistTxt">Jarak: -- cm</span>
      </div>
      <div class="barwrap"><div id="wBar" class="barfill"></div></div>
      <div style="display:flex;justify-content:space-between;font-size:11px;color:var(--mut);flex-wrap:wrap;gap:6px">
        <span id="wMeta">Float: -- | Siklus: 0/jam</span>
        <span id="wFaultTxt"></span>
      </div>
    </div>

    <div class="card">
      <h2>Sensor Gas Amonia MQ (D32) <span id="bGas" class="pill">PREHEAT</span></h2>
      <div style="display:flex;justify-content:space-between;font-size:13px;flex-wrap:wrap;gap:6px">
        <span>ADC EMA: <strong id="gEma">--</strong> (Raw: <span id="gRaw">--</span>)</span>
        <span>Tegangan: <strong id="gVolt">--</strong> V</span>
      </div>
    </div>

    <div class="card">
      <h2>Kontrol 4 Relay (UART2 Arduino Uno)
        <button id="btnToggleMode" class="btn btn-sm" onclick="toggleMode()">Ubah ke MANUAL</button>
      </h2>
      <div class="hint" id="modeHint">Mode AUTO aktif.</div>
      <div class="rgrid">
        <button id="rb1" class="rbtn" onclick="toggleRelay('r1_misting')"><span id="rl1">Embun/Mist [R1]</span><strong id="rs1">OFF</strong></button>
        <button id="rb2" class="rbtn" onclick="toggleRelay('r2_fan')"><span id="rl2">Kipas [R2]</span><strong id="rs2">OFF</strong></button>
        <button id="rb3" class="rbtn" onclick="toggleRelay('r3_water_pump')"><span id="rl3">Pompa Air [R3]</span><strong id="rs3">OFF</strong></button>
        <button id="rb4" class="rbtn" onclick="toggleRelay('r4_light')"><span id="rl4">Lampu [R4]</span><strong id="rs4">OFF</strong></button>
      </div>
    </div>
  </section>

  <!-- TAB 2: 42 VARIABEL DINAMIS (ZERO HARDCODE) -->
  <section id="tCfg" class="pane">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;gap:6px;flex-wrap:wrap">
      <small style="color:var(--mut)">Polling dijeda otomatis saat Anda mengisi form agar bebas lag.</small>
      <button class="btn btn-sm" onclick="loadConfig(true)">Muat Ulang Form</button>
    </div>

    <details class="grp" open>
      <summary>1. Kalibrasi Tangki Air &amp; Proteksi Pompa</summary>
      <div class="grp-body">
        <div class="grid2 formgrid">
          <div class="fld"><label>Jarak Penuh / 100% (cm)</label><input id="f_tank_full_cm" type="number" step="0.5"></div>
          <div class="fld"><label>Jarak Kosong / 0% (cm)</label><input id="f_tank_empty_cm" type="number" step="0.5"></div>
          <div class="fld"><label>Batas Blind-Zone Sensor (cm)</label><input id="f_us_min_valid_cm" type="number" step="0.5"></div>
          <div class="fld"><label>Pompa NYALA jika Level &le; (%)</label><input id="f_water_low_pct" type="number" step="1"></div>
          <div class="fld"><label>Pompa MATI jika Level &ge; (%)</label><input id="f_water_high_pct" type="number" step="1"></div>
          <div class="fld"><label>Maks Durasi Pompa (dtk)</label><input id="f_pump_max_run_sec" type="number" step="1"></div>
          <div class="fld"><label>Batas Anti Dry-Run (dtk)</label><input id="f_pump_dryrun_sec" type="number" step="1"></div>
          <div class="fld"><label>Maks Siklus Pompa / Jam (Anti Bocor)</label><input id="f_pump_max_per_hr" type="number" step="1"></div>
        </div>
        <label class="chk"><input id="f_us_enabled" type="checkbox"> Aktifkan Sensor Ultrasonik (matikan jika belum dipasang)</label>
        <label class="chk"><input id="f_use_float_switch" type="checkbox"> Aktifkan Pelampung Float Switch D27 (Override Cutoff)</label>
      </div>
    </details>

    <details class="grp">
      <summary>2. Ambang Kipas Exhaust - Hysteresis</summary>
      <div class="grp-body">
        <div class="grid2 formgrid">
          <div class="fld"><label>Suhu Kipas ON (&deg;C)</label><input id="f_fan_temp_on" type="number" step="0.1"></div>
          <div class="fld"><label>Suhu Kipas OFF (&deg;C)</label><input id="f_fan_temp_off" type="number" step="0.1"></div>
          <div class="fld"><label>THI Kipas ON</label><input id="f_fan_thi_on" type="number" step="0.5"></div>
          <div class="fld"><label>THI Kipas OFF</label><input id="f_fan_thi_off" type="number" step="0.5"></div>
          <div class="fld"><label>RH Kipas ON (%)</label><input id="f_fan_rh_on" type="number" step="1"></div>
          <div class="fld"><label>RH Kipas OFF (%)</label><input id="f_fan_rh_off" type="number" step="1"></div>
        </div>
      </div>
    </details>

    <details class="grp">
      <summary>3. Ambang Penyemprot Embun / Misting</summary>
      <div class="grp-body">
        <div class="grid2 formgrid">
          <div class="fld"><label>Suhu Mist ON (&deg;C)</label><input id="f_mist_temp_on" type="number" step="0.1"></div>
          <div class="fld"><label>Suhu Mist OFF (&deg;C)</label><input id="f_mist_temp_off" type="number" step="0.1"></div>
          <div class="fld"><label>Batas Maks RH Mist (%)</label><input id="f_mist_max_rh" type="number" step="1"></div>
          <div class="fld"><label>Durasi Semprot (dtk)</label><input id="f_mist_on_sec" type="number" step="1"></div>
          <div class="fld"><label>Jeda / Cooldown (dtk)</label><input id="f_mist_cooldown_sec" type="number" step="5"></div>
        </div>
      </div>
    </details>

    <details class="grp">
      <summary>4. Sensor Gas Amonia MQ (D32)</summary>
      <div class="grp-body">
        <label class="chk"><input id="f_gas_enabled" type="checkbox"> Aktifkan Sensor Gas MQ (matikan jika belum dipasang)</label>
        <div class="grid2 formgrid">
          <div class="fld"><label>ADC Aman / Kipas OFF</label><input id="f_gas_safe_adc" type="number" step="50"></div>
          <div class="fld"><label>ADC Waspada / Kipas ON</label><input id="f_gas_warn_adc" type="number" step="50"></div>
          <div class="fld"><label>ADC Bahaya (Alert Kritis)</label><input id="f_gas_danger_adc" type="number" step="50"></div>
        </div>
      </div>
    </details>

    <details class="grp">
      <summary>5. Kalibrasi Offset &amp; Peran Sensor Suhu</summary>
      <div class="grp-body">
        <div class="grid2 formgrid">
          <div class="fld"><label>Offset Suhu DHT (&deg;C, -5..+5)</label><input id="f_dht_temp_offset" type="number" step="0.1"></div>
          <div class="fld"><label>Offset Kelembapan DHT (%, -20..+20)</label><input id="f_dht_hum_offset" type="number" step="0.5"></div>
          <div class="fld"><label>Peringatan Suhu Air Minum (&deg;C)</label><input id="f_water_temp_warn_c" type="number" step="0.5"></div>
          <div class="fld"><label>Auto-Fallback Manual (menit, 0=OFF)</label><input id="f_manual_timeout_min" type="number" step="1"></div>
        </div>
        <label class="chk"><input id="f_dht4_inside_coop" type="checkbox"> Masukkan DHT4 (D21) ke rata-rata suhu kandang</label>
        <label class="chk"><input id="f_ds18_in_coop_avg" type="checkbox"> Masukkan DS18B20 (D4) ke rata-rata suhu kandang (matikan jika di air minum)</label>
      </div>
    </details>

    <details class="grp">
      <summary>6. Jadwal Lampu Fotoperiod &amp; Zona Waktu</summary>
      <div class="grp-body">
        <label class="chk"><input id="f_light_enabled" type="checkbox"> Aktifkan Jadwal Lampu Otomatis (butuh jam NTP)</label>
        <div class="grid2 formgrid">
          <div class="fld"><label>Sesi Pagi Mulai</label><input id="f_light_morn_start" type="time"></div>
          <div class="fld"><label>Sesi Pagi Selesai</label><input id="f_light_morn_end" type="time"></div>
          <div class="fld"><label>Sesi Sore Mulai</label><input id="f_light_eve_start" type="time"></div>
          <div class="fld"><label>Sesi Sore Selesai</label><input id="f_light_eve_end" type="time"></div>
          <div class="fld"><label>Zona Waktu</label>
            <select id="f_gmt_offset_hr">
              <option value="7">WIB (UTC+7)</option>
              <option value="8">WITA (UTC+8)</option>
              <option value="9">WIT (UTC+9)</option>
            </select>
          </div>
        </div>
      </div>
    </details>

    <details class="grp">
      <summary>7. Pemetaan Channel Relay (Tukar R1–R4 Bebas)</summary>
      <div class="grp-body">
        <div class="warnbox">Setiap fungsi WAJIB memilih channel berbeda (R1..R4). Pastikan proteksi fisik di terminal relay cocok (Pompa DC 12V = Dioda Flyback 1N5408; Beban AC 220V = MCB 2A + RC Snubber).</div>
        <div class="grid2 formgrid">
          <div class="fld"><label>Fungsi Embun / Misting</label>
            <select id="f_ch_mist"><option value="1">Relay 1 (R1 - Pin 7 Uno)</option><option value="2">Relay 2 (R2 - Pin 6 Uno)</option><option value="3">Relay 3 (R3 - Pin 5 Uno)</option><option value="4">Relay 4 (R4 - Pin 4 Uno)</option></select>
          </div>
          <div class="fld"><label>Fungsi Kipas Exhaust</label>
            <select id="f_ch_fan"><option value="1">Relay 1 (R1 - Pin 7 Uno)</option><option value="2">Relay 2 (R2 - Pin 6 Uno)</option><option value="3">Relay 3 (R3 - Pin 5 Uno)</option><option value="4">Relay 4 (R4 - Pin 4 Uno)</option></select>
          </div>
          <div class="fld"><label>Fungsi Pompa Air Minum</label>
            <select id="f_ch_water"><option value="1">Relay 1 (R1 - Pin 7 Uno)</option><option value="2">Relay 2 (R2 - Pin 6 Uno)</option><option value="3">Relay 3 (R3 - Pin 5 Uno)</option><option value="4">Relay 4 (R4 - Pin 4 Uno)</option></select>
          </div>
          <div class="fld"><label>Fungsi Lampu Fotoperiod</label>
            <select id="f_ch_light"><option value="1">Relay 1 (R1 - Pin 7 Uno)</option><option value="2">Relay 2 (R2 - Pin 6 Uno)</option><option value="3">Relay 3 (R3 - Pin 5 Uno)</option><option value="4">Relay 4 (R4 - Pin 4 Uno)</option></select>
          </div>
        </div>
      </div>
    </details>

    <button class="btn btn-pri" onclick="saveControlVars()">Simpan Semua Variabel Kontrol</button>
  </section>

  <!-- TAB 3: JARINGAN & WEBSITE API -->
  <section id="tNet" class="pane">
    <div class="card">
      <h2>Koneksi Wi-Fi Rumah (STA) <span id="bSta" class="pill">OFFLINE</span></h2>
      <div class="hint" id="staInfo" style="margin-bottom:8px">IP STA: -</div>
      <div class="grid2 formgrid">
        <div class="fld"><label>SSID Wi-Fi Rumah / Router</label><input id="f_sta_ssid" type="text" placeholder="Nama Wi-Fi"></div>
        <div class="fld"><label>Password Wi-Fi (kosongkan jika tidak ubah)</label><input id="f_sta_pass" type="password" placeholder="********"></div>
      </div>
    </div>

    <div class="card">
      <h2>Integrasi Website &amp; Smart Localhost</h2>
      <label class="chk"><input id="f_cloud_enabled" type="checkbox"> Aktifkan Kirim Data HTTPS ke Website (banuamanu.id)</label>
      <div class="fld"><label>URL Endpoint API Website</label><input id="f_api_url" type="text"></div>
      <div class="grid2 formgrid">
        <div class="fld"><label>Device ID</label><input id="f_device_id" type="text"></div>
        <div class="fld"><label>API Key / Bearer Token (kosongkan jika tetap)</label><input id="f_api_key" type="password" placeholder="Token dari banuamanu.id"></div>
        <div class="fld"><label>Interval Kirim Web (detik, 10..300)</label><input id="f_telemetry_sec" type="number" step="5"></div>
        <div class="fld"><label>Smart Timer Idle Localhost (detik, 30..600)</label><input id="f_ap_duration_sec" type="number" step="10"></div>
      </div>
      <button class="btn btn-pri" onclick="saveNetVars()">Simpan Jaringan &amp; Website API</button>
    </div>

    <div class="card" style="border-color:rgba(239,68,68,.4)">
      <h2>Pemulihan Pabrik (Factory Reset)</h2>
      <div class="hint" style="margin-bottom:8px">Mengembalikan seluruh ambang batas, channel relay (R1..R4), dan jadwal lampu ke default pabrik. Kredensial Wi-Fi &amp; API Key tetap aman.</div>
      <button class="btn btn-err" style="width:100%" onclick="doFactoryReset()">Reset Semua Ambang ke Default Pabrik</button>
    </div>
  </section>
</div>
<div id="toast" class="toast"></div>

<script>
let lastLive=null, activeTab='tMon', autoPoll=true, holdTimer=null;
let apActive=false, apRemLocal=0, lastPingMs=0, inFlight=false;
const $=id=>document.getElementById(id);

function toast(msg){
  const t=$('toast'); t.textContent=msg; t.style.display='block';
  clearTimeout(t._tm); t._tm=setTimeout(()=>t.style.display='none',3200);
}
function openTab(id,btn){
  activeTab=id;
  document.querySelectorAll('.pane').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(b=>b.classList.remove('active'));
  $(id).classList.add('active'); btn.classList.add('active');
  smartActivityPing();
  if(id==='tMon') pollLive(true);
}
function minToTime(m){
  return String(Math.floor((m||0)/60)).padStart(2,'0')+':'+String((m||0)%60).padStart(2,'0');
}
function timeToMin(v){
  if(!v||!v.includes(':')) return 0;
  const p=v.split(':'); return (parseInt(p[0],10)||0)*60+(parseInt(p[1],10)||0);
}
function fmt(v,suf,dec=1){return (v===null||v===undefined||isNaN(v))?'--':Number(v).toFixed(dec)+(suf||'');}

function smartActivityPing(){
  if(!apActive) return;
  const now=Date.now();
  if(apRemLocal<45 && (now-lastPingMs>15000)){
    lastPingMs=now;
    fetch('/api/ap',{method:'POST',headers:{'Content-Type':'application/json'},body:'{"action":"ping"}'})
      .then(r=>r.json()).then(j=>{if(j&&j.ap_remaining_sec!==undefined){apRemLocal=j.ap_remaining_sec;$('apRem').textContent=apRemLocal;}})
      .catch(()=>{});
  }
}
['click','input','touchstart','keydown'].forEach(ev=>document.addEventListener(ev,smartActivityPing,{passive:true}));

function fillForms(payload){
  const c=payload.config||{};
  const numIds=['tank_full_cm','tank_empty_cm','us_min_valid_cm','water_low_pct','water_high_pct',
    'pump_max_run_sec','pump_dryrun_sec','pump_max_per_hr','fan_temp_on','fan_temp_off',
    'fan_thi_on','fan_thi_off','fan_rh_on','fan_rh_off','mist_temp_on','mist_temp_off',
    'mist_max_rh','mist_on_sec','mist_cooldown_sec','gas_safe_adc','gas_warn_adc','gas_danger_adc',
    'dht_temp_offset','dht_hum_offset','water_temp_warn_c','manual_timeout_min',
    'telemetry_sec','ap_duration_sec'];
  numIds.forEach(k=>{if($('f_'+k) && c[k]!==undefined) $('f_'+k).value=c[k];});

  const chkIds=['us_enabled','use_float_switch','gas_enabled','dht4_inside_coop',
    'ds18_in_coop_avg','light_enabled','cloud_enabled'];
  chkIds.forEach(k=>{if($('f_'+k) && c[k]!==undefined) $('f_'+k).checked=!!c[k];});

  ['ch_mist','ch_fan','ch_water','ch_light'].forEach(k=>{
    if($('f_'+k) && c[k]!==undefined) $('f_'+k).value=String(c[k]);
  });

  $('f_light_morn_start').value=minToTime(c.light_morn_start);
  $('f_light_morn_end').value=minToTime(c.light_morn_end);
  $('f_light_eve_start').value=minToTime(c.light_eve_start);
  $('f_light_eve_end').value=minToTime(c.light_eve_end);
  if(c.gmt_offset_hr!==undefined) $('f_gmt_offset_hr').value=String(c.gmt_offset_hr);

  $('f_sta_ssid').value=payload.sta_ssid||'';
  $('f_sta_pass').value='';
  $('f_api_url').value=c.api_url||'';
  $('f_device_id').value=payload.device_id||'';
  $('f_api_key').value='';
}

async function loadConfig(showMsg){
  try{
    const res=await fetch('/api/config',{cache:'no-store'});
    if(!res.ok) return;
    fillForms(await res.json());
    if(showMsg) toast('42 variabel dimuat ulang dari ESP32.');
  }catch(e){}
}

function renderLive(d){
  lastLive=d;
  const h=d.health||{}, c=d.climate||{}, w=d.water||{}, g=d.gas||{}, r=d.relays||{}, n=d.network||{};
  $('subInfo').textContent=d.device_id+' | Up '+d.uptime_sec+'s | Boot #'+h.boot_count+' ('+h.last_reset+')';
  $('bLive').textContent='LIVE'; $('bLive').className='pill ok';
  $('bArd').textContent=d.arduino_online?'ARD OK':'ARD OFF';
  $('bArd').className='pill '+(d.arduino_online?'ok':'err');
  $('bMode').textContent=d.mode;
  $('bMode').className='pill '+(d.mode==='AUTO'?'ok':'warn');

  apActive=!!n.ap_active;
  apRemLocal=n.ap_remaining_sec||0;
  $('apBar').style.display=apActive?'flex':'none';
  if(apActive) $('apRem').textContent=apRemLocal;

  const fb=$('faultBar');
  if(h.critical){
    fb.className='faultbar crit';
    $('faultTitle').textContent='FAILSAFE KRITIS AKTIF (LED D23 KEDIP CEPAT)';
    $('faultText').textContent=h.fault_summary+' | Reset terakhir: '+h.last_reset+' (Abnormal: '+h.abnormal_resets+')';
  }else if(h.sensor_warning || (h.fault_mask||0)!==0){
    fb.className='faultbar warn';
    $('faultTitle').textContent='PERINGATAN SENSOR / SISTEM (LED D23 KEDIP)';
    $('faultText').textContent=h.fault_summary;
  }else{
    fb.className='faultbar';
  }

  $('kTavg').textContent=fmt(c.coop_avg_temp_c,' C');
  $('kTmax').textContent=fmt(c.coop_max_temp_c,' C');
  $('kTdlt').textContent=fmt(c.temp_gradient_c,' C');
  $('kHavg').textContent=fmt(c.coop_avg_humidity_pct,' %');
  $('kHmax').textContent=fmt(c.coop_max_humidity_pct,' %');
  $('kThi').textContent=fmt(c.thi,'');
  $('bTherm').textContent=c.thermal_status||'--';
  $('bTherm').className='pill '+(c.thermal_status==='NYAMAN'?'ok':(c.thermal_status==='WASPADA'||c.thermal_status==='DINGIN'?'warn':'err'));

  const ds=d.waterproof_probe||{};
  $('kDs').textContent=ds.ok?fmt(ds.temp_c,' C',2):'ERROR';
  const warmWater=(ds.ok && !n.ds18_in_coop_avg && ds.temp_c>=(n.water_temp_warn_c||27));
  $('kDsSub').textContent=(n.ds18_in_coop_avg?'Peran: Suhu Kandang':'Peran: Air Minum')+(warmWater?' [AIR HANGAT!]':'');

  const names=['Zona 1 Kiri','Zona 2 Tengah','Zona 3 Kanan','Zona 4 Atas/Luar'];
  $('dhtGrid').innerHTML=(d.dht_zones||[]).map((z,i)=>`
    <div class="zbox ${z.ok?'':'bad'}">
      <div class="zt"><span>${names[i]||z.zone} (D${z.pin})</span><span>${z.ok?'OK':'ERR'}</span></div>
      <div class="zv">${z.ok?(fmt(z.temp_c,' C')+' | '+fmt(z.humidity_pct,'%')):'TIDAK TERBACA'}</div>
    </div>`).join('');

  if(!w.enabled){
    $('bWater').textContent='DISABLED'; $('bWater').className='pill';
    $('wPctTxt').textContent='Sensor Ultrasonik dinonaktifkan';
    $('wDistTxt').textContent='--'; $('wBar').style.width='0%';
  }else{
    const pct=(w.level_pct===null||w.level_pct===undefined)?0:w.level_pct;
    $('wPctTxt').textContent='Level: '+fmt(w.level_pct,'%');
    $('wDistTxt').textContent='Jarak: '+fmt(w.distance_cm,' cm');
    $('wBar').style.width=Math.max(0,Math.min(100,pct))+'%';
    $('bWater').textContent=w.pump_fault?'FAULT':(w.distance_cm===null?'ERR':'OK');
    $('bWater').className='pill '+(w.pump_fault||w.distance_cm===null?'err':'ok');
  }
  $('wMeta').textContent='Float D27: '+(w.float_full?'PENUH':'BELUM')+' | Siklus pompa: '+(w.cycles_this_hr||0)+'/'+(w.pump_max_per_hr||6)+' per jam';
  $('wFaultTxt').textContent=w.pump_fault?('KUNCI: '+w.fault_reason):'';

  $('gEma').textContent=g.enabled?g.adc_ema:'--';
  $('gRaw').textContent=g.enabled?g.adc_raw:'--';
  $('gVolt').textContent=g.enabled?fmt(g.voltage_v,'',2):'--';
  $('bGas').textContent=g.status||'--';
  $('bGas').className='pill '+(g.status==='AMAN'?'ok':(g.status==='BAHAYA'?'err':'warn'));

  const isAuto=(d.mode==='AUTO');
  $('btnToggleMode').textContent=isAuto?'Ubah ke MANUAL':'Kembali ke AUTO';
  $('modeHint').textContent=isAuto
    ?'Mode AUTO aktif (Core 1 RTOS + 8-Lapis Failsafe).'
    :'Mode MANUAL aktif! Otomatis kembali ke AUTO setelah '+(n.manual_timeout_min||30)+' menit idle.';

  $('rl1').textContent='Embun/Mist [R'+(r.ch_mist||1)+']';
  $('rl2').textContent='Kipas [R'+(r.ch_fan||2)+']';
  $('rl3').textContent='Pompa Air [R'+(r.ch_water||3)+']';
  $('rl4').textContent='Lampu [R'+(r.ch_light||4)+']';

  const rmap=[['rb1','rs1',r.r1_misting],['rb2','rs2',r.r2_fan],['rb3','rs3',r.r3_water_pump],['rb4','rs4',r.r4_light]];
  rmap.forEach(([b,s,v])=>{
    $(b).className='rbtn'+(v?' on':'');
    $(b).disabled=isAuto;
    $(s).textContent=v?'ON':'OFF';
  });

  $('bSta').textContent=n.sta_connected?'TERHUBUNG':'OFFLINE';
  $('bSta').className='pill '+(n.sta_connected?'ok':'warn');
  $('staInfo').textContent=n.sta_connected?('Terhubung ke '+n.sta_ssid+' | IP: '+n.sta_ip+' | RSSI: '+d.wifi_rssi+' dBm'):'Belum terhubung ke Wi-Fi rumah.';
}

async function pollLive(userActive){
  if(inFlight) return;
  inFlight=true;
  try{
    const res=await fetch(userActive?'/api/live?active=1':'/api/live',{cache:'no-store'});
    if(!res.ok) throw new Error('HTTP '+res.status);
    renderLive(await res.json());
  }catch(e){
    $('bLive').textContent='PUTUS'; $('bLive').className='pill err';
  }finally{
    inFlight=false;
  }
}

function toggleRefreshMode(){
  autoPoll=!autoPoll;
  $('refLbl').textContent=autoPoll?'Auto (3 dtk)':'Hemat (Manual/Tahan)';
  $('btnRefMode').textContent=autoPoll?'Mode Hemat':'Mode Auto';
  toast(autoPoll?'Auto-refresh 3 dtk aktif.':'Mode Hemat aktif: 0 polling otomatis, pakai Baca / Tahan.');
}

// Tombol Tahan: Pantau Cepat (berhenti otomatis saat dilepas!)
const bh=$('btnHold');
function startHold(e){
  e.preventDefault();
  bh.classList.add('holding');
  bh.textContent='Memantau... (Lepas utk Stop)';
  pollLive(true);
  clearInterval(holdTimer);
  holdTimer=setInterval(()=>pollLive(true),1200);
}
function stopHold(){
  if(!holdTimer && !bh.classList.contains('holding')) return;
  clearInterval(holdTimer); holdTimer=null;
  bh.classList.remove('holding');
  bh.textContent='Tahan: Pantau Cepat';
}
bh.addEventListener('pointerdown',startHold);
['pointerup','pointerleave','pointercancel'].forEach(ev=>bh.addEventListener(ev,stopHold));

async function postJson(url,obj){
  const res=await fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(obj)});
  return res.json();
}

async function toggleMode(){
  if(!lastLive) return;
  const next=(lastLive.mode==='AUTO')?'MANUAL':'AUTO';
  await postJson('/api/control',{mode:next});
  toast('Mode diubah ke '+next);
  setTimeout(()=>pollLive(true),150);
}

async function toggleRelay(key){
  if(!lastLive||lastLive.mode==='AUTO') return;
  const body={}; body[key]=!lastLive.relays[key];
  await postJson('/api/control',body);
  setTimeout(()=>pollLive(true),150);
}

async function resetFaults(){
  await postJson('/api/control',{reset_water_fault:true,clear_reset_alert:true});
  toast('Fault pompa & alert reset dibersihkan.');
  setTimeout(()=>pollLive(true),150);
}

async function apAct(action){
  const r=await postJson('/api/ap',{action});
  if(action==='extend'){
    apRemLocal=r.ap_remaining_sec||60;
    $('apRem').textContent=apRemLocal;
    toast('Smart Timer di-reset ('+apRemLocal+' dtk).');
  }
  if(action==='off') toast('Localhost dimatikan. Tekan tombol D14 untuk menyalakan lagi.');
}

async function saveControlVars(){
  const chs=[parseInt($('f_ch_mist').value,10),parseInt($('f_ch_fan').value,10),
             parseInt($('f_ch_water').value,10),parseInt($('f_ch_light').value,10)];
  if(new Set(chs).size!==4){
    toast('GAGAL: Channel Relay R1..R4 tidak boleh ada yang kembar!');
    return;
  }
  const p={
    tank_full_cm:parseFloat($('f_tank_full_cm').value),
    tank_empty_cm:parseFloat($('f_tank_empty_cm').value),
    us_min_valid_cm:parseFloat($('f_us_min_valid_cm').value),
    water_low_pct:parseFloat($('f_water_low_pct').value),
    water_high_pct:parseFloat($('f_water_high_pct').value),
    pump_max_run_sec:parseInt($('f_pump_max_run_sec').value,10),
    pump_dryrun_sec:parseInt($('f_pump_dryrun_sec').value,10),
    pump_max_per_hr:parseInt($('f_pump_max_per_hr').value,10),
    us_enabled:$('f_us_enabled').checked,
    use_float_switch:$('f_use_float_switch').checked,
    fan_temp_on:parseFloat($('f_fan_temp_on').value),
    fan_temp_off:parseFloat($('f_fan_temp_off').value),
    fan_thi_on:parseFloat($('f_fan_thi_on').value),
    fan_thi_off:parseFloat($('f_fan_thi_off').value),
    fan_rh_on:parseFloat($('f_fan_rh_on').value),
    fan_rh_off:parseFloat($('f_fan_rh_off').value),
    mist_temp_on:parseFloat($('f_mist_temp_on').value),
    mist_temp_off:parseFloat($('f_mist_temp_off').value),
    mist_max_rh:parseFloat($('f_mist_max_rh').value),
    mist_on_sec:parseInt($('f_mist_on_sec').value,10),
    mist_cooldown_sec:parseInt($('f_mist_cooldown_sec').value,10),
    gas_enabled:$('f_gas_enabled').checked,
    gas_safe_adc:parseInt($('f_gas_safe_adc').value,10),
    gas_warn_adc:parseInt($('f_gas_warn_adc').value,10),
    gas_danger_adc:parseInt($('f_gas_danger_adc').value,10),
    dht_temp_offset:parseFloat($('f_dht_temp_offset').value),
    dht_hum_offset:parseFloat($('f_dht_hum_offset').value),
    water_temp_warn_c:parseFloat($('f_water_temp_warn_c').value),
    manual_timeout_min:parseInt($('f_manual_timeout_min').value,10),
    dht4_inside_coop:$('f_dht4_inside_coop').checked,
    ds18_in_coop_avg:$('f_ds18_in_coop_avg').checked,
    light_enabled:$('f_light_enabled').checked,
    light_morn_start:timeToMin($('f_light_morn_start').value),
    light_morn_end:timeToMin($('f_light_morn_end').value),
    light_eve_start:timeToMin($('f_light_eve_start').value),
    light_eve_end:timeToMin($('f_light_eve_end').value),
    gmt_offset_hr:parseInt($('f_gmt_offset_hr').value,10),
    ch_mist:chs[0],ch_fan:chs[1],ch_water:chs[2],ch_light:chs[3]
  };
  const r=await postJson('/api/settings',p);
  toast(r.adjusted?'Tersimpan! Sebagian nilai disesuaikan ke batas aman.':'Semua variabel & channel relay tersimpan!');
  loadConfig(false);
  pollLive(true);
}

async function saveNetVars(){
  const p={
    sta_ssid:$('f_sta_ssid').value.trim(),
    sta_pass:$('f_sta_pass').value,
    cloud_enabled:$('f_cloud_enabled').checked,
    api_url:$('f_api_url').value.trim(),
    device_id:$('f_device_id').value.trim(),
    api_key:$('f_api_key').value.trim(),
    telemetry_sec:parseInt($('f_telemetry_sec').value,10),
    ap_duration_sec:parseInt($('f_ap_duration_sec').value,10)
  };
  const r=await postJson('/api/settings',p);
  toast(r.adjusted?'Tersimpan (sebagian disesuaikan ke rentang aman).':'Pengaturan Jaringan & API tersimpan!');
  loadConfig(false);
  pollLive(true);
}

async function doFactoryReset(){
  if(!confirm('Reset semua ambang batas & channel relay ke default pabrik?')) return;
  const r=await postJson('/api/factory-reset',{});
  toast(r.msg||'Default pabrik dipulihkan.');
  loadConfig(false);
  pollLive(true);
}

// Hitung mundur lokal tiap 1 dtk agar tampilan Smart Timer mulus
setInterval(()=>{
  if(apActive && apRemLocal>0){ apRemLocal--; $('apRem').textContent=apRemLocal; }
},1000);

// Polling ringan HANYA saat di Tab Monitor & Mode Auto aktif (0 polling saat ketik form!)
setInterval(()=>{
  if(autoPoll && activeTab==='tMon' && !holdTimer) pollLive(false);
},3000);

loadConfig(false);
pollLive(false);
</script>
</body>
</html>
)rawliteral";

#endif // WEB_UI_H
