#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>BanuaManu Coop v5.0 RTOS</title>
<style>
:root{
  --bg:#0b1220;--card:#131d31;--card2:#0f172a;--line:#24324d;
  --txt:#e5eefc;--mut:#94a3b8;--pri:#10b981;--warn:#f59e0b;--err:#ef4444;--info:#38bdf8;
}
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--txt);padding:10px;padding-bottom:68px;font-size:14px;line-height:1.4}
.wrap{max-width:760px;margin:0 auto}
header{display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;padding:11px 12px;background:var(--card);border:1px solid var(--line);border-radius:14px;margin-bottom:8px}
.brand h1{font-size:16px;color:#fff;display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.brand small{color:var(--mut);font-size:11px}
.badges{display:flex;gap:5px;flex-wrap:wrap}
.pill{padding:3px 9px;border-radius:999px;font-size:11px;font-weight:700;background:#1e293b;color:var(--mut);border:1px solid var(--line)}
.pill.ok{background:rgba(16,185,129,.15);color:#34d399;border-color:rgba(16,185,129,.4)}
.pill.warn{background:rgba(245,158,11,.15);color:#fbbf24;border-color:rgba(245,158,11,.4)}
.pill.err{background:rgba(239,68,68,.18);color:#f87171;border-color:rgba(239,68,68,.5)}
.clkbar{display:flex;justify-content:space-between;align-items:center;gap:6px;flex-wrap:wrap;padding:7px 11px;border-radius:11px;background:var(--card);border:1px solid var(--line);margin-bottom:8px;font-size:12px}
.apbar{display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;padding:8px 11px;border-radius:11px;background:rgba(56,189,248,.12);border:1px solid rgba(56,189,248,.35);margin-bottom:8px;font-size:12px}
.apbar strong{color:#7dd3fc}
.faultbar{display:none;padding:9px 11px;border-radius:11px;margin-bottom:8px;font-size:12px}
.faultbar.warn{display:block;background:rgba(245,158,11,.14);border:1px solid rgba(245,158,11,.45);color:#fde68a}
.faultbar.crit{display:block;background:rgba(239,68,68,.18);border:1px solid rgba(239,68,68,.55);color:#fecaca}
.tabs{display:grid;grid-template-columns:repeat(4,1fr);gap:5px;margin-bottom:10px}
.tab{padding:9px 4px;border-radius:10px;border:1px solid var(--line);background:var(--card);color:var(--mut);font-weight:700;font-size:12px;cursor:pointer;text-align:center}
.tab.active{background:var(--pri);color:#042f2e;border-color:var(--pri)}
.pane{display:none}
.pane.active{display:block}
.refbar{display:flex;justify-content:space-between;align-items:center;gap:6px;flex-wrap:wrap;background:var(--card);border:1px solid var(--line);border-radius:11px;padding:8px 10px;margin-bottom:9px;font-size:12px}
.holdbtn{user-select:none;-webkit-user-select:none;touch-action:none;background:rgba(16,185,129,.18);border-color:#10b981;color:#6ee7b7}
.holdbtn.holding{background:var(--pri);color:#042f2e}
.card{background:var(--card);border:1px solid var(--line);border-radius:13px;padding:12px;margin-bottom:10px}
.card h2{font-size:14px;color:#fff;margin-bottom:8px;display:flex;justify-content:space-between;align-items:center;gap:6px;flex-wrap:wrap}
.kpis{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
@media(min-width:540px){.kpis{grid-template-columns:repeat(4,1fr)}}
.kpi{background:var(--card2);border:1px solid var(--line);border-radius:10px;padding:9px}
.kpi .lbl{font-size:11px;color:var(--mut)}
.kpi .val{font-size:19px;font-weight:800;margin-top:2px;color:#fff}
.kpi .sub{font-size:11px;color:var(--mut);margin-top:2px}
.grid2{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
@media(max-width:440px){.grid2.formgrid{grid-template-columns:1fr}}
.barwrap{height:13px;background:#0b1220;border:1px solid var(--line);border-radius:999px;overflow:hidden;margin:7px 0}
.barfill{height:100%;background:linear-gradient(90deg,#0284c7,#38bdf8);width:0%;transition:width .35s}
.rgrid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin-top:8px}
.rbtn{padding:11px 9px;border-radius:11px;border:1px solid var(--line);background:var(--card2);color:var(--txt);font-weight:700;cursor:pointer;text-align:left;display:flex;justify-content:space-between;align-items:center}
.rbtn.on{background:rgba(16,185,129,.18);border-color:#10b981;color:#6ee7b7}
.rbtn:disabled{opacity:.65;cursor:not-allowed}
.tblwrap{overflow-x:auto}
table.stbl{width:100%;border-collapse:collapse;font-size:12.5px}
table.stbl th{background:#162238;color:#7dd3fc;text-align:left;padding:8px 7px;border-bottom:1px solid var(--line);font-size:11.5px}
table.stbl td{padding:8px 7px;border-bottom:1px solid #1e293b;vertical-align:middle}
table.stbl tr.bad td{background:rgba(239,68,68,.09)}
button,.btn{font-family:inherit;font-weight:700;border-radius:9px;border:1px solid var(--line);padding:8px 11px;cursor:pointer;font-size:12px;background:#1e293b;color:#fff}
.btn-pri{background:var(--pri);color:#042f2e;border-color:var(--pri);width:100%;padding:12px;font-size:14px;margin-top:6px}
.btn-warn{background:rgba(245,158,11,.2);border-color:#f59e0b;color:#fde68a}
.btn-err{background:rgba(239,68,68,.2);border-color:#ef4444;color:#fecaca}
.btn-info{background:rgba(56,189,248,.18);border-color:#38bdf8;color:#bae6fd}
.btn-sm{padding:5px 9px;font-size:11px}
.jumpbar{display:flex;gap:5px;flex-wrap:wrap;margin-bottom:9px}
.jumpbar a{text-decoration:none;background:#162238;color:#7dd3fc;border:1px solid var(--line);padding:5px 9px;border-radius:999px;font-size:11px;font-weight:700}
.fld{margin-bottom:8px}
.fld label{display:block;font-size:11px;color:var(--mut);margin-bottom:3px}
.fld input[type=number],.fld input[type=text],.fld input[type=password],.fld input[type=time],.fld select{
  width:100%;padding:8px 9px;border-radius:8px;border:1px solid var(--line);background:var(--card2);color:#fff;font-size:13px
}
.chk{display:flex;align-items:center;gap:8px;padding:7px 9px;background:var(--card2);border:1px solid var(--line);border-radius:8px;margin-bottom:7px;font-size:12px;cursor:pointer}
.chk input{width:16px;height:16px;accent-color:var(--pri)}
.hint{font-size:11px;color:var(--mut);margin-top:3px}
.infobox{background:rgba(56,189,248,.10);border:1px solid rgba(56,189,248,.35);color:#bae6fd;border-radius:9px;padding:8px 10px;font-size:11.5px;margin-bottom:8px}
.warnbox{background:rgba(245,158,11,.12);border:1px solid rgba(245,158,11,.4);color:#fde68a;border-radius:9px;padding:8px 10px;font-size:11.5px;margin-bottom:8px}
.toast{position:fixed;left:50%;bottom:14px;transform:translateX(-50%);background:#0f172a;border:1px solid var(--pri);color:#fff;padding:10px 16px;border-radius:999px;font-size:12px;font-weight:700;display:none;z-index:99;box-shadow:0 8px 24px rgba(0,0,0,.5);max-width:92%;text-align:center}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="brand">
      <h1>BanuaManu Coop <span class="pill ok">v5.0 RTOS</span></h1>
      <small id="subInfo">Memuat data sensor...</small>
    </div>
    <div class="badges">
      <span id="bLive" class="pill">SYNC</span>
      <span id="bArd" class="pill">ARD</span>
      <span id="bMode" class="pill">AUTO</span>
    </div>
  </header>

  <div class="clkbar">
    <div>Jam Kandang: <strong id="clkVal">--:--:--</strong> <span id="clkSrc" class="pill">UNSYNC</span> | Lampu: <strong id="clkWin">18:00-22:00</strong></div>
    <button class="btn btn-sm btn-info" onclick="syncPhoneClock(true)">Sinkron Jam HP</button>
  </div>

  <div id="apBar" class="apbar" style="display:none">
    <div><strong>Smart Localhost:</strong> Mati dlm <strong id="apRem">--</strong> dtk jika idle &bull; <em>Keluar/putus otomatis kembali AUTO</em></div>
    <div style="display:flex;gap:5px">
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
    <button class="tab active" onclick="openTab('tSum',this)">Ringkasan</button>
    <button class="tab" onclick="openTab('tTbl',this)">Tabel Sensor</button>
    <button class="tab" onclick="openTab('tCfg',this)">Ubah Variabel</button>
    <button class="tab" onclick="openTab('tNet',this)">Jaringan &amp; Web</button>
  </div>

  <!-- TAB 1: RINGKASAN, KONTROL RELAY & TUKAR RELAY REAL-TIME -->
  <section id="tSum" class="pane active">
    <div class="card">
      <h2>Ringkasan Iklim &amp; Air Minum <span id="bTherm" class="pill">INIT</span></h2>
      <div class="kpis">
        <div class="kpi"><div class="lbl">Suhu Rata-rata</div><div class="val" id="kTavg">--</div><div class="sub">Max: <span id="kTmax">--</span> | dT: <span id="kTdlt">--</span></div></div>
        <div class="kpi"><div class="lbl">Kelembapan</div><div class="val" id="kHavg">--</div><div class="sub">Max: <span id="kHmax">--</span></div></div>
        <div class="kpi"><div class="lbl">Indeks THI</div><div class="val" id="kThi">--</div><div class="sub">Target &lt; 72</div></div>
        <div class="kpi"><div class="lbl">Suhu 5 Waterproof</div><div class="val" id="kDs">--</div><div class="sub" id="kDsSub">Pin D4</div></div>
      </div>
      <div style="margin-top:9px;display:flex;justify-content:space-between;font-size:12px">
        <span id="wPctTxt">Tangki Air: --%</span>
        <span id="wDistTxt">Jarak: -- cm</span>
      </div>
      <div class="barwrap"><div id="wBar" class="barfill"></div></div>
      <div style="display:flex;justify-content:space-between;font-size:11px;color:var(--mut);flex-wrap:wrap;gap:6px">
        <span id="wMeta">Float D27: -- | Siklus: 0/jam</span>
        <span id="wFaultTxt" style="color:#f87171;font-weight:700"></span>
      </div>
    </div>

    <div class="card">
      <h2>Kontrol 4 Relay (UART2 Arduino Uno)
        <button id="btnToggleMode" class="btn btn-sm" onclick="toggleMode()">Ubah ke MANUAL</button>
      </h2>
      <div id="modeHint" class="infobox">Mode AUTO aktif. Jika diubah ke MANUAL untuk uji relay, sistem otomatis kembali ke AUTO begitu HP putus (&gt;5 dtk) atau Localhost AP mati!</div>
      <div id="noticeBox" class="warnbox" style="display:none"></div>
      <div class="rgrid">
        <button id="rb1" class="rbtn" onclick="toggleRelay('r1_misting')"><span id="rl1">Embun/Mist [R1]</span><strong id="rs1">OFF</strong></button>
        <button id="rb2" class="rbtn" onclick="toggleRelay('r2_fan')"><span id="rl2">Kipas [R2]</span><strong id="rs2">OFF</strong></button>
        <button id="rb3" class="rbtn" onclick="toggleRelay('r3_water_pump')"><span id="rl3">Pompa Air [R3]</span><strong id="rs3">OFF</strong></button>
        <button id="rb4" class="rbtn" onclick="toggleRelay('r4_light')"><span id="rl4">Lampu [R4]</span><strong id="rs4">OFF</strong></button>
      </div>
      <div class="hint" style="margin-top:7px">Jika ada relay yang menyala/mati terbalik (logika terbalik), atur <strong>Balik Logika (Invert)</strong> pada <strong>Tab Ubah Variabel &rarr; Bagian 6</strong>.</div>
    </div>

    <div class="card">
      <h2>Tukar Relay Real-Time (Jika Salah Pasang Kabel)</h2>
      <div class="hint" style="margin-bottom:8px">Pilih 2 fungsi yang ingin ditukar channel fisiknya (mis. tukar <strong>Lampu</strong> dengan <strong>Pompa Air</strong>), lalu klik <strong>Tukar Sekarang!</strong> — langsung aktif tanpa bongkar kabel!</div>
      <div class="grid2 formgrid">
        <div class="fld"><label>Fungsi Relay Pertama</label>
          <select id="swapA">
            <option value="mist">Embun / Misting</option>
            <option value="fan">Kipas Exhaust</option>
            <option value="water">Pompa Air Minum</option>
            <option value="light" selected>Lampu (18:00-22:00)</option>
          </select>
        </div>
        <div class="fld"><label>Ditukar dengan Fungsi Relay Kedua</label>
          <select id="swapB">
            <option value="mist">Embun / Misting</option>
            <option value="fan">Kipas Exhaust</option>
            <option value="water" selected>Pompa Air Minum</option>
            <option value="light">Lampu (18:00-22:00)</option>
          </select>
        </div>
      </div>
      <button class="btn btn-info" style="width:100%;padding:10px" onclick="doSwapRelay()">Tukar Channel Relay Sekarang!</button>
    </div>
  </section>

  <!-- TAB 2: TABEL SENSOR INDEPENDEN BERURUT (1..6) -->
  <section id="tTbl" class="pane">
    <div class="refbar">
      <div>Mode Baca: <strong id="refLbl">Auto (3 dtk)</strong></div>
      <div style="display:flex;gap:5px;flex-wrap:wrap">
        <button id="btnRefMode" class="btn btn-sm" onclick="toggleRefreshMode()">Mode Hemat</button>
        <button class="btn btn-sm" onclick="pollLive(true)">Baca Sekarang</button>
        <button id="btnHold" class="btn btn-sm holdbtn">Tahan: Pantau Cepat</button>
      </div>
    </div>

    <div class="card">
      <h2>Tabel Nilai Masing-Masing Sensor (Independen &amp; Berurut)</h2>
      <div class="tblwrap">
        <table class="stbl">
          <thead>
            <tr><th>No</th><th>Nama Sensor</th><th>Pin</th><th>Nilai Utama</th><th>Info Tambahan</th><th>Status</th></tr>
          </thead>
          <tbody id="sensorTblBody">
            <tr><td colspan="6" style="color:var(--mut)">Memuat data sensor...</td></tr>
          </tbody>
        </table>
      </div>
      <div class="hint" style="margin-top:8px">Urutan tetap: 1-4 Sensor Suhu &amp; RH (DHT22), 5 Sensor Suhu Waterproof (DS18B20), 6 Sensor Jarak Ultrasonik + Float Switch. (Sensor Gas telah dihapus pada v5.0; Pin D32 kosong aman.)</div>
    </div>
  </section>

  <!-- TAB 3: UBAH 39 VARIABEL KONTROL (SEMUA TERBUKA & JELAS!) -->
  <section id="tCfg" class="pane">
    <div class="infobox">
      <strong>Total 48 Variabel Dinamis (0 Hardcode):</strong> 39 variabel kontrol di bawah ini + 9 variabel jaringan di Tab <em>Jaringan &amp; Web</em>. Polling otomatis dijeda saat Anda mengisi form ini.
      <div style="margin-top:6px"><button class="btn btn-sm" onclick="loadConfig(true)">Muat Ulang Nilai dari ESP32</button></div>
    </div>

    <div class="jumpbar">
      <a href="#g1">1. Tangki (10)</a>
      <a href="#g2">2. Kipas (6)</a>
      <a href="#g3">3. Embun (5)</a>
      <a href="#g4">4. Suhu (5)</a>
      <a href="#g5">5. Lampu (4)</a>
      <a href="#g6">6. Relay (9)</a>
    </div>

    <div id="g1" class="card">
      <h2>1. Tangki Air Minum &amp; Pompa (10 Variabel)</h2>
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
      <label class="chk"><input id="f_us_enabled" type="checkbox"> Aktifkan Sensor Jarak Ultrasonik (matikan jika belum dipasang)</label>
      <label class="chk"><input id="f_use_float_switch" type="checkbox"> Aktifkan Pelampung Float Switch D27 (Override Cutoff)</label>
    </div>

    <div id="g2" class="card">
      <h2>2. Ambang Kipas Exhaust — Hysteresis (6 Variabel)</h2>
      <div class="grid2 formgrid">
        <div class="fld"><label>Suhu Kipas ON (&deg;C)</label><input id="f_fan_temp_on" type="number" step="0.1"></div>
        <div class="fld"><label>Suhu Kipas OFF (&deg;C)</label><input id="f_fan_temp_off" type="number" step="0.1"></div>
        <div class="fld"><label>THI Kipas ON</label><input id="f_fan_thi_on" type="number" step="0.5"></div>
        <div class="fld"><label>THI Kipas OFF</label><input id="f_fan_thi_off" type="number" step="0.5"></div>
        <div class="fld"><label>RH Kipas ON (%)</label><input id="f_fan_rh_on" type="number" step="1"></div>
        <div class="fld"><label>RH Kipas OFF (%)</label><input id="f_fan_rh_off" type="number" step="1"></div>
      </div>
    </div>

    <div id="g3" class="card">
      <h2>3. Ambang Penyemprot Embun / Misting (5 Variabel)</h2>
      <div class="grid2 formgrid">
        <div class="fld"><label>Suhu Embun ON (&deg;C)</label><input id="f_mist_temp_on" type="number" step="0.1"></div>
        <div class="fld"><label>Suhu Embun OFF (&deg;C)</label><input id="f_mist_temp_off" type="number" step="0.1"></div>
        <div class="fld"><label>Batas Maks RH Embun (%)</label><input id="f_mist_max_rh" type="number" step="1"></div>
        <div class="fld"><label>Durasi Semprot (dtk)</label><input id="f_mist_on_sec" type="number" step="1"></div>
        <div class="fld"><label>Jeda / Cooldown (dtk)</label><input id="f_mist_cooldown_sec" type="number" step="5"></div>
      </div>
    </div>

    <div id="g4" class="card">
      <h2>4. Kalibrasi &amp; Peran Sensor Suhu (5 Variabel)</h2>
      <div class="grid2 formgrid">
        <div class="fld"><label>Offset Suhu DHT (&deg;C, -5..+5)</label><input id="f_dht_temp_offset" type="number" step="0.1"></div>
        <div class="fld"><label>Offset Kelembapan DHT (%, -20..+20)</label><input id="f_dht_hum_offset" type="number" step="0.5"></div>
        <div class="fld"><label>Peringatan Suhu Air Minum (&deg;C)</label><input id="f_water_temp_warn_c" type="number" step="0.5"></div>
      </div>
      <label class="chk"><input id="f_dht4_inside_coop" type="checkbox"> Masukkan Suhu 4 (D21) ke rata-rata suhu kandang</label>
      <label class="chk"><input id="f_ds18_in_coop_avg" type="checkbox"> Masukkan Suhu 5 Waterproof (D4) ke rata-rata kandang (matikan jika di air minum)</label>
    </div>

    <div id="g5" class="card">
      <h2>5. Jadwal Lampu Berbasis Waktu — Bukan Suhu! (4 Variabel)</h2>
      <div class="infobox">Lampu dikontrol <strong>100% berdasarkan WAKTU</strong> (default <strong>18:00 nyala &rarr; 22:00 mati</strong>, sisanya MATI). Jam otomatis tersinkron saat HP membuka halaman ini maupun via NTP internet.</div>
      <label class="chk"><input id="f_light_enabled" type="checkbox"> Aktifkan Kontrol Lampu Otomatis Berbasis Waktu</label>
      <div class="grid2 formgrid">
        <div class="fld"><label>Jam Lampu NYALA (Default 18:00)</label><input id="f_light_start_min" type="time"></div>
        <div class="fld"><label>Jam Lampu MATI (Default 22:00)</label><input id="f_light_end_min" type="time"></div>
        <div class="fld"><label>Zona Waktu Indonesia</label>
          <select id="f_gmt_offset_hr">
            <option value="7">WIB (UTC+7)</option>
            <option value="8">WITA (UTC+8)</option>
            <option value="9">WIT (UTC+9)</option>
          </select>
        </div>
      </div>
    </div>

    <div id="g6" class="card">
      <h2>6. Relay: Mapping Channel, Balik Logika (Invert) &amp; Interlock (9 Variabel)</h2>
      <div class="warnbox">Setiap fungsi WAJIB memilih channel berbeda (R1..R4). Jika ada channel relay yang menyala saat harusnya mati (terbalik), centang <strong>Balik Logika (Invert)</strong> pada channel fisik tersebut.</div>
      <div class="grid2 formgrid">
        <div class="fld"><label>Channel Fungsi Embun / Misting</label>
          <select id="f_ch_mist"><option value="1">Relay 1 (R1 - Pin 7 Uno)</option><option value="2">Relay 2 (R2 - Pin 6 Uno)</option><option value="3">Relay 3 (R3 - Pin 5 Uno)</option><option value="4">Relay 4 (R4 - Pin 4 Uno)</option></select>
        </div>
        <div class="fld"><label>Channel Fungsi Kipas Exhaust</label>
          <select id="f_ch_fan"><option value="1">Relay 1 (R1 - Pin 7 Uno)</option><option value="2">Relay 2 (R2 - Pin 6 Uno)</option><option value="3">Relay 3 (R3 - Pin 5 Uno)</option><option value="4">Relay 4 (R4 - Pin 4 Uno)</option></select>
        </div>
        <div class="fld"><label>Channel Fungsi Pompa Air Minum</label>
          <select id="f_ch_water"><option value="1">Relay 1 (R1 - Pin 7 Uno)</option><option value="2">Relay 2 (R2 - Pin 6 Uno)</option><option value="3">Relay 3 (R3 - Pin 5 Uno)</option><option value="4">Relay 4 (R4 - Pin 4 Uno)</option></select>
        </div>
        <div class="fld"><label>Channel Fungsi Lampu</label>
          <select id="f_ch_light"><option value="1">Relay 1 (R1 - Pin 7 Uno)</option><option value="2">Relay 2 (R2 - Pin 6 Uno)</option><option value="3">Relay 3 (R3 - Pin 5 Uno)</option><option value="4">Relay 4 (R4 - Pin 4 Uno)</option></select>
        </div>
      </div>
      <div class="grid2">
        <label class="chk"><input id="f_inv_r1" type="checkbox"> Balik Logika R1 (Invert)</label>
        <label class="chk"><input id="f_inv_r2" type="checkbox"> Balik Logika R2 (Invert)</label>
        <label class="chk"><input id="f_inv_r3" type="checkbox"> Balik Logika R3 (Invert)</label>
        <label class="chk"><input id="f_inv_r4" type="checkbox"> Balik Logika R4 (Invert)</label>
      </div>
      <label class="chk"><input id="f_pump_interlock" type="checkbox"> Aktifkan Pump Interlock (cegah Embun &amp; Pompa Air nyala bersamaan)</label>
    </div>

    <button class="btn btn-pri" onclick="saveControlVars()">Simpan Semua 39 Variabel Kontrol</button>
  </section>

  <!-- TAB 4: JARINGAN, SMART AP & WEBSITE API (9 VARIABEL) -->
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
      <h2>Website banuamanu.id &amp; Timer Localhost (9 Variabel)</h2>
      <label class="chk"><input id="f_cloud_enabled" type="checkbox"> Aktifkan Kirim Data HTTPS ke Website (banuamanu.id)</label>
      <div class="fld"><label>URL Endpoint API Website</label><input id="f_api_url" type="text"></div>
      <div class="grid2 formgrid">
        <div class="fld"><label>Device ID</label><input id="f_device_id" type="text"></div>
        <div class="fld"><label>API Key / Bearer Token (kosongkan jika tetap)</label><input id="f_api_key" type="password" placeholder="Token dari banuamanu.id"></div>
        <div class="fld"><label>Interval Kirim Web (dtk, 10..300)</label><input id="f_telemetry_sec" type="number" step="5"></div>
        <div class="fld"><label>Smart Timer Idle AP (dtk, 30..600)</label><input id="f_ap_duration_sec" type="number" step="10"></div>
        <div class="fld"><label>Fallback Manual via Wi-Fi STA (mnt, 0=OFF)</label><input id="f_manual_timeout_min" type="number" step="1"></div>
      </div>
      <button class="btn btn-pri" onclick="saveNetVars()">Simpan 9 Variabel Jaringan &amp; API</button>
    </div>

    <div class="card" style="border-color:rgba(239,68,68,.4)">
      <h2>Pemulihan Pabrik (Factory Reset)</h2>
      <div class="hint" style="margin-bottom:8px">Mengembalikan seluruh ambang batas, jadwal lampu 18:00-22:00, channel relay (R1..R4), dan polaritas invert ke default pabrik. Wi-Fi &amp; API Key tetap aman.</div>
      <button class="btn btn-err" style="width:100%" onclick="doFactoryReset()">Reset Semua Variabel ke Default Pabrik</button>
    </div>
  </section>
</div>
<div id="toast" class="toast"></div>

<script>
let lastLive=null, activeTab='tSum', autoPoll=true, holdTimer=null;
let apActive=false, apRemLocal=0, lastPingMs=0, inFlight=false, ctrlBusy=false, clockSyncedOnce=false;
const $=id=>document.getElementById(id);

function toast(msg){
  const t=$('toast'); t.textContent=msg; t.style.display='block';
  clearTimeout(t._tm); t._tm=setTimeout(()=>t.style.display='none',3600);
}
function openTab(id,btn){
  activeTab=id;
  document.querySelectorAll('.pane').forEach(p=>p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(b=>b.classList.remove('active'));
  $(id).classList.add('active'); btn.classList.add('active');
  smartActivityPing();
  if(id==='tSum'||id==='tTbl') pollLive(true);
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

async function syncPhoneClock(showToast){
  try{
    const epoch=Math.floor(Date.now()/1000);
    const r=await postJson('/api/time',{epoch});
    if(r && r.ok){
      clockSyncedOnce=true;
      $('clkVal').textContent=r.time_str||'--:--:--';
      if(showToast) toast('Jam kandang tersinkron dari HP: '+r.time_str);
      pollLive(true);
    }
  }catch(e){}
}

function fillForms(payload){
  const c=payload.config||{};
  const numIds=['tank_full_cm','tank_empty_cm','us_min_valid_cm','water_low_pct','water_high_pct',
    'pump_max_run_sec','pump_dryrun_sec','pump_max_per_hr','fan_temp_on','fan_temp_off',
    'fan_thi_on','fan_thi_off','fan_rh_on','fan_rh_off','mist_temp_on','mist_temp_off',
    'mist_max_rh','mist_on_sec','mist_cooldown_sec','dht_temp_offset','dht_hum_offset',
    'water_temp_warn_c','manual_timeout_min','telemetry_sec','ap_duration_sec'];
  numIds.forEach(k=>{if($('f_'+k) && c[k]!==undefined) $('f_'+k).value=c[k];});

  const chkIds=['us_enabled','use_float_switch','dht4_inside_coop','ds18_in_coop_avg',
    'light_enabled','inv_r1','inv_r2','inv_r3','inv_r4','pump_interlock','cloud_enabled'];
  chkIds.forEach(k=>{if($('f_'+k) && c[k]!==undefined) $('f_'+k).checked=!!c[k];});

  ['ch_mist','ch_fan','ch_water','ch_light'].forEach(k=>{
    if($('f_'+k) && c[k]!==undefined) $('f_'+k).value=String(c[k]);
  });

  $('f_light_start_min').value=minToTime(c.light_start_min);
  $('f_light_end_min').value=minToTime(c.light_end_min);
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
    if(showMsg) toast('48 variabel dimuat ulang dari ESP32.');
  }catch(e){}
}

function renderLive(d){
  lastLive=d;
  const h=d.health||{}, c=d.climate||{}, w=d.water||{}, r=d.relays||{}, n=d.network||{}, ck=d.clock||{};
  $('subInfo').textContent=d.device_id+' | Up '+d.uptime_sec+'s | 48 Variabel Dinamis';
  $('bLive').textContent='LIVE'; $('bLive').className='pill ok';
  $('bArd').textContent=d.arduino_online?'ARD OK':'ARD OFF';
  $('bArd').className='pill '+(d.arduino_online?'ok':'err');
  $('bMode').textContent=d.mode;
  $('bMode').className='pill '+(d.mode==='AUTO'?'ok':'warn');

  // Clock bar & auto-sync dari browser HP bila ESP32 belum punya jam!
  $('clkVal').textContent=ck.time_str||'--:--:--';
  $('clkSrc').textContent=ck.synced?(ck.source+' UTC+'+(ck.gmt_offset||8)):'BELUM SINKRON';
  $('clkSrc').className='pill '+(ck.synced?'ok':'warn');
  $('clkWin').textContent=(ck.light_enabled?(ck.light_window||'18:00-22:00'):'OFF');
  if(!ck.synced && !clockSyncedOnce){ clockSyncedOnce=true; syncPhoneClock(false); }

  apActive=!!n.ap_active;
  apRemLocal=n.ap_remaining_sec||0;
  $('apBar').style.display=apActive?'flex':'none';
  if(apActive) $('apRem').textContent=apRemLocal;

  const fb=$('faultBar');
  if(h.critical){
    fb.className='faultbar crit';
    $('faultTitle').textContent='FAILSAFE KRITIS AKTIF (LED D23 KEDIP CEPAT)';
    $('faultText').textContent=h.fault_summary+' | Reset terakhir: '+h.last_reset;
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

  // Water summary
  if(!w.enabled){
    $('wPctTxt').textContent='Tangki Air: Sensor Jarak OFF';
    $('wDistTxt').textContent='--'; $('wBar').style.width='0%';
  }else{
    const pct=(w.level_pct===null||w.level_pct===undefined)?0:w.level_pct;
    $('wPctTxt').textContent='Tangki Air: '+fmt(w.level_pct,'%');
    $('wDistTxt').textContent='Jarak: '+fmt(w.distance_cm,' cm');
    $('wBar').style.width=Math.max(0,Math.min(100,pct))+'%';
  }
  $('wMeta').textContent='Float D27: '+(w.float_full?'PENUH':'BELUM')+' | Siklus pompa: '+(w.cycles_this_hr||0)+'/'+(w.pump_max_per_hr||6)+' per jam';
  $('wFaultTxt').textContent=w.pump_fault?('KUNCI: '+w.fault_reason):'';

  // Tab 2: Tabel Sensor Independen Berurut (1..6)
  let rows='';
  (d.dht_zones||[]).forEach((z,i)=>{
    rows+=`<tr class="${z.ok?'':'bad'}">
      <td><strong>${i+1}</strong></td>
      <td>Sensor Suhu ${i+1} (DHT22)</td>
      <td>D${z.pin}</td>
      <td><strong>${z.ok?fmt(z.temp_c,' &deg;C'):'--'}</strong></td>
      <td>RH: ${z.ok?fmt(z.humidity_pct,' %'):'--'}</td>
      <td><span class="pill ${z.ok?'ok':'err'}">${z.ok?'OK':'ERROR'}</span></td>
    </tr>`;
  });
  rows+=`<tr class="${ds.ok?'':'bad'}">
    <td><strong>5</strong></td>
    <td>Sensor Suhu 5 Waterproof (DS18B20)</td>
    <td>D${ds.pin||4}</td>
    <td><strong>${ds.ok?fmt(ds.temp_c,' &deg;C',2):'--'}</strong></td>
    <td>${n.ds18_in_coop_avg?'Suhu Kandang':'Air Minum'}${warmWater?' [Hangat]':''}</td>
    <td><span class="pill ${ds.ok?'ok':'err'}">${ds.ok?'OK':'ERROR'}</span></td>
  </tr>`;
  const usOk=(w.enabled && w.distance_cm!==null && w.distance_cm!==undefined);
  const usBadge=!w.enabled?'<span class="pill">OFF</span>':(usOk?'<span class="pill ok">OK</span>':'<span class="pill err">ERROR</span>');
  rows+=`<tr class="${(w.enabled && !usOk)?'bad':''}">
    <td><strong>6</strong></td>
    <td>Sensor Jarak Ultrasonik</td>
    <td>D25/D26</td>
    <td><strong>${usOk?fmt(w.distance_cm,' cm'):'--'}</strong></td>
    <td>Level: ${usOk?fmt(w.level_pct,' %'):'--'} | Float: ${w.float_full?'PENUH':'BELUM'}</td>
    <td>${usBadge}</td>
  </tr>`;
  $('sensorTblBody').innerHTML=rows;

  // Relays & notice
  const isAuto=(d.mode==='AUTO');
  $('btnToggleMode').textContent=isAuto?'Ubah ke MANUAL':'Kembali ke AUTO';
  $('modeHint').textContent=isAuto
    ?'Mode AUTO aktif. Lampu 100% mengikuti jam ('+(ck.light_window||'18:00-22:00')+').'
    :'Mode MANUAL aktif untuk uji! Begitu HP putus (>5 dtk) atau AP mati, alat otomatis kembali ke AUTO & pulihkan jadwal!';

  const nb=$('noticeBox');
  if(d.notice && d.notice.length>0){ nb.style.display='block'; nb.textContent='Info: '+d.notice; }
  else { nb.style.display='none'; }

  const inv=[!!r.inv_r1,!!r.inv_r2,!!r.inv_r3,!!r.inv_r4];
  const tagCh=ch=>'R'+ch+(inv[ch-1]?' INV':'');
  $('rl1').textContent='Embun/Mist ['+tagCh(r.ch_mist||1)+']';
  $('rl2').textContent='Kipas ['+tagCh(r.ch_fan||2)+']';
  $('rl3').textContent='Pompa Air ['+tagCh(r.ch_water||3)+']';
  $('rl4').textContent='Lampu ['+tagCh(r.ch_light||4)+']';

  const rmap=[['rb1','rs1',r.r1_misting],['rb2','rs2',r.r2_fan],['rb3','rs3',r.r3_water_pump],['rb4','rs4',r.r4_light]];
  rmap.forEach(([b,s,v])=>{
    $(b).className='rbtn'+(v?' on':'');
    $(b).disabled=isAuto||ctrlBusy;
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
  toast(autoPoll?'Auto-refresh 3 dtk aktif.':'Mode Hemat aktif: 0 polling latar belakang.');
}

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
  if(!lastLive||ctrlBusy) return;
  ctrlBusy=true;
  try{
    const next=(lastLive.mode==='AUTO')?'MANUAL':'AUTO';
    const live=await postJson('/api/control',{mode:next});
    renderLive(live);
    toast(next==='MANUAL'?'Mode MANUAL aktif (otomatis balik AUTO saat keluar Localhost).':'Kembali ke Mode AUTO!');
  }finally{ctrlBusy=false;if(lastLive)renderLive(lastLive);}
}

async function toggleRelay(key){
  if(!lastLive||lastLive.mode==='AUTO'||ctrlBusy) return;
  ctrlBusy=true;
  try{
    const body={}; body[key]=!lastLive.relays[key];
    const live=await postJson('/api/control',body);
    renderLive(live);
    if(live && live.notice) toast(live.notice);
  }finally{ctrlBusy=false;if(lastLive)renderLive(lastLive);}
}

async function doSwapRelay(){
  const a=$('swapA').value, b=$('swapB').value;
  if(a===b){ toast('Pilih 2 fungsi relay yang berbeda!'); return; }
  const r=await postJson('/api/swap-relay',{a,b});
  if(r && r.ok){
    toast('Berhasil ditukar! Sekarang '+a.toUpperCase()+' = R'+r.ch_a+' dan '+b.toUpperCase()+' = R'+r.ch_b);
    loadConfig(false);
    pollLive(true);
  }else{
    toast(r.err||'Gagal menukar relay.');
  }
}

async function resetFaults(){
  const live=await postJson('/api/control',{reset_water_fault:true,clear_reset_alert:true});
  renderLive(live);
  toast('Fault pompa & alert reset dibersihkan.');
}

async function apAct(action){
  const r=await postJson('/api/ap',{action});
  if(action==='extend'){
    apRemLocal=r.ap_remaining_sec||60;
    $('apRem').textContent=apRemLocal;
    toast('Smart Timer di-reset ('+apRemLocal+' dtk).');
  }
  if(action==='off') toast('Localhost dimatikan -> Alat otomatis kembali ke MODE AUTO!');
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
    dht_temp_offset:parseFloat($('f_dht_temp_offset').value),
    dht_hum_offset:parseFloat($('f_dht_hum_offset').value),
    water_temp_warn_c:parseFloat($('f_water_temp_warn_c').value),
    dht4_inside_coop:$('f_dht4_inside_coop').checked,
    ds18_in_coop_avg:$('f_ds18_in_coop_avg').checked,
    light_enabled:$('f_light_enabled').checked,
    light_start_min:timeToMin($('f_light_start_min').value),
    light_end_min:timeToMin($('f_light_end_min').value),
    gmt_offset_hr:parseInt($('f_gmt_offset_hr').value,10),
    ch_mist:chs[0],ch_fan:chs[1],ch_water:chs[2],ch_light:chs[3],
    inv_r1:$('f_inv_r1').checked,inv_r2:$('f_inv_r2').checked,
    inv_r3:$('f_inv_r3').checked,inv_r4:$('f_inv_r4').checked,
    pump_interlock:$('f_pump_interlock').checked
  };
  const r=await postJson('/api/settings',p);
  toast(r.adjusted?'Tersimpan! Sebagian nilai disesuaikan ke batas aman.':'Semua 39 variabel kontrol tersimpan permanen!');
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
    ap_duration_sec:parseInt($('f_ap_duration_sec').value,10),
    manual_timeout_min:parseInt($('f_manual_timeout_min').value,10)
  };
  const r=await postJson('/api/settings',p);
  toast(r.adjusted?'Tersimpan (sebagian disesuaikan ke rentang aman).':'9 variabel Jaringan & API tersimpan!');
  loadConfig(false);
  pollLive(true);
}

async function doFactoryReset(){
  if(!confirm('Reset seluruh ambang, jadwal lampu 18:00-22:00 & channel relay ke default pabrik?')) return;
  const r=await postJson('/api/factory-reset',{});
  toast(r.msg||'Default pabrik dipulihkan.');
  loadConfig(false);
  pollLive(true);
}

setInterval(()=>{
  if(apActive && apRemLocal>0){ apRemLocal--; $('apRem').textContent=apRemLocal; }
},1000);

setInterval(()=>{
  if(autoPoll && (activeTab==='tSum'||activeTab==='tTbl') && !holdTimer) pollLive(false);
},3000);

loadConfig(false);
pollLive(false);
</script>
</body>
</html>
)rawliteral";

#endif // WEB_UI_H
