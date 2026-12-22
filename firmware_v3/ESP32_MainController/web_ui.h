#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

// Dashboard Monitoring Lokal Responsif (v3.0) + Kontrol Smart Timed Hotspot AP
// Disimpan di Flash (PROGMEM) agar hemat RAM ESP32.
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>BanuaManu v3 — Monitor Kandang</title>
<style>
  :root{--bg:#0f172a;--card:#1e293b;--line:#334155;--txt:#f8fafc;--mut:#94a3b8;
        --ok:#22c55e;--warn:#f59e0b;--bad:#ef4444;--pri:#38bdf8;}
  *{box-sizing:border-box;margin:0;padding:0;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
  body{background:var(--bg);color:var(--txt);padding:12px;max-width:720px;margin:0 auto;padding-bottom:40px}
  header{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:10px;flex-wrap:wrap}
  h1{font-size:1.12rem}
  .sub{font-size:.74rem;color:var(--mut)}
  .badge{padding:4px 10px;border-radius:99px;font-size:.72rem;font-weight:700;border:1px solid var(--line);background:#0b1220}
  .b-ok{color:var(--ok);border-color:var(--ok)} .b-warn{color:var(--warn);border-color:var(--warn)} .b-bad{color:var(--bad);border-color:var(--bad)}
  .ap-bar{display:flex;justify-content:space-between;align-items:center;gap:8px;background:#172554;border:1px solid #1d4ed8;border-radius:10px;padding:8px 10px;margin-bottom:10px;font-size:.76rem;flex-wrap:wrap}
  .ap-actions{display:flex;gap:6px}
  .sbtn{padding:5px 9px;border-radius:7px;border:none;font-size:.72rem;font-weight:700;cursor:pointer}
  .tabs{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-bottom:10px}
  .tab{padding:10px;border-radius:10px;border:1px solid var(--line);background:var(--card);color:var(--mut);font-weight:700;cursor:pointer;text-align:center}
  .tab.active{background:var(--pri);color:#0f172a;border-color:var(--pri)}
  .card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:12px;margin-bottom:10px}
  .ctitle{font-size:.82rem;color:var(--mut);font-weight:700;text-transform:uppercase;letter-spacing:.4px;margin-bottom:8px;display:flex;justify-content:space-between;align-items:center}
  .kpi-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
  .kpi{background:#0f172a;border-radius:10px;padding:10px;text-align:center;border:1px solid var(--line)}
  .kpi .v{font-size:1.32rem;font-weight:800;color:var(--pri)} .kpi .l{font-size:.7rem;color:var(--mut);margin-top:2px}
  .dht-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
  .zbox{background:#0f172a;border:1px solid var(--line);border-radius:10px;padding:9px}
  .zbox .zn{font-size:.74rem;color:var(--mut);font-weight:600}
  .zbox .zv{font-size:1.05rem;font-weight:800;margin-top:3px;display:flex;justify-content:space-between}
  .bar-bg{height:14px;background:#0f172a;border-radius:99px;overflow:hidden;border:1px solid var(--line);margin:8px 0}
  .bar-fill{height:100%;background:linear-gradient(90deg,#0284c7,#38bdf8);width:0%;transition:width .4s}
  .row{display:flex;justify-content:space-between;align-items:center;font-size:.84rem;padding:5px 0;border-bottom:1px dashed #293548}
  .row:last-child{border-bottom:none}
  .rgrid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
  .rbtn{background:#0f172a;border:1px solid var(--line);border-radius:12px;padding:11px;color:var(--txt);text-align:left;cursor:pointer}
  .rbtn.on{border-color:var(--ok);background:#052e16}
  .rbtn .rt{font-size:.82rem;font-weight:700} .rbtn .rs{font-size:.72rem;color:var(--mut);margin-top:3px}
  .rbtn.on .rs{color:var(--ok);font-weight:700}
  .btn{width:100%;padding:10px;border-radius:10px;border:none;font-weight:700;cursor:pointer;margin-top:6px;font-size:.86rem}
  .btn-pri{background:var(--pri);color:#0f172a} .btn-bad{background:var(--bad);color:#fff}
  .alert{background:#450a0a;border:1px solid var(--bad);color:#fecaca;padding:10px;border-radius:10px;font-size:.8rem;margin-bottom:10px;display:none}
  label{display:block;font-size:.76rem;color:var(--mut);margin:8px 0 3px;font-weight:600}
  input[type=text],input[type=password],input[type=number]{width:100%;padding:9px;border-radius:8px;border:1px solid var(--line);background:#0f172a;color:var(--txt);font-size:.88rem}
  .chk{display:flex;align-items:center;gap:8px;margin-top:10px;font-size:.84rem}
  .grid2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
  .hidden{display:none}
  .toast{position:fixed;bottom:14px;left:50%;transform:translateX(-50%);background:#0ea5e9;color:#0f172a;padding:8px 16px;border-radius:99px;font-weight:700;font-size:.82rem;display:none;z-index:99}
</style>
</head>
<body>
<header>
  <div>
    <h1>BanuaManu Smart Coop v3</h1>
    <div class="sub" id="devMeta">Menghubungkan ke ESP32...</div>
  </div>
  <div style="display:flex;gap:6px;align-items:center">
    <span class="badge" id="liveBadge">OFFLINE</span>
    <span class="badge" id="ardBadge">ARD: --</span>
  </div>
</header>

<div class="ap-bar" id="apBar">
  <div><b>Smart Hotspot:</b> <span id="apTimer">--</span></div>
  <div class="ap-actions">
    <button class="sbtn" style="background:#38bdf8;color:#0f172a" onclick="apAction('extend')">+5 Menit</button>
    <button class="sbtn" style="background:#ef4444;color:#fff" onclick="apAction('off')">Matikan AP</button>
  </div>
</div>

<div class="tabs">
  <div class="tab active" id="tabMon" onclick="showTab('mon')">Monitor Real-Time</div>
  <div class="tab" id="tabSet" onclick="showTab('set')">Pengaturan & Wi-Fi</div>
</div>

<div id="faultBox" class="alert"></div>

<div id="secMon">
  <div class="card">
    <div class="ctitle">
      <span>Iklim Kandang (Rata-Rata 4x DHT)</span>
      <span class="badge" id="thStatus">--</span>
    </div>
    <div class="kpi-grid">
      <div class="kpi"><div class="v" id="avgT">--</div><div class="l">Suhu Avg (°C)</div></div>
      <div class="kpi"><div class="v" id="avgH">--</div><div class="l">Lembap Avg (%)</div></div>
      <div class="kpi"><div class="v" id="thiVal">--</div><div class="l">Indeks THI</div></div>
    </div>
  </div>

  <div class="card">
    <div class="ctitle"><span>Detail 4x Sensor DHT22/V182</span><span class="sub" id="deltaT">Delta: -- °C</span></div>
    <div class="dht-grid">
      <div class="zbox"><div class="zn">Z1 - Kiri / Inlet (D33)</div><div class="zv"><span id="z1t">--°C</span><span id="z1h" style="color:var(--pri)">--%</span></div></div>
      <div class="zbox"><div class="zn">Z2 - Tengah / Ayam (D18)</div><div class="zv"><span id="z2t">--°C</span><span id="z2h" style="color:var(--pri)">--%</span></div></div>
      <div class="zbox"><div class="zn">Z3 - Kanan / Exhaust (D19)</div><div class="zv"><span id="z3t">--°C</span><span id="z3h" style="color:var(--pri)">--%</span></div></div>
      <div class="zbox"><div class="zn">Z4 - Atas / Luar (D21)</div><div class="zv"><span id="z4t">--°C</span><span id="z4h" style="color:var(--pri)">--%</span></div></div>
    </div>
  </div>

  <div class="card">
    <div class="ctitle"><span>1x DS18B20 Waterproof & Gas Amonia (MQ)</span></div>
    <div class="row"><span>Suhu Probe Waterproof (D4)</span><strong id="dsTemp">-- °C</strong></div>
    <div class="row"><span>Kualitas Udara / Gas MQ (D32)</span><strong id="gasInfo">--</strong></div>
    <div class="row"><span>Status Udara Kandang</span><span class="badge" id="gasBadge">--</span></div>
  </div>

  <div class="card">
    <div class="ctitle"><span>Tangki Air Minum (Ultrasonik D25/D26)</span><strong id="watPct">--%</strong></div>
    <div class="bar-bg"><div class="bar-fill" id="watBar"></div></div>
    <div class="row"><span>Jarak Permukaan Air</span><strong id="watCm">-- cm</strong></div>
    <div class="row"><span>Float Switch Pengaman (D27)</span><strong id="fltSt">--</strong></div>
    <button class="btn btn-bad hidden" id="btnResetFault" onclick="sendCtrl({reset_water_fault:true})">Reset Lockout Pompa Air Minum</button>
  </div>

  <div class="card">
    <div class="ctitle">
      <span>Aktuator Relay (4-Channel)</span>
      <button class="badge" style="cursor:pointer;color:var(--pri);border-color:var(--pri)" id="modeBtn" onclick="toggleMode()">MODE: --</button>
    </div>
    <div class="rgrid">
      <button class="rbtn" id="rb1" onclick="toggleRelay('r1_misting')"><div class="rt">R1: Penyemprot Embun</div><div class="rs" id="rs1">OFF</div></button>
      <button class="rbtn" id="rb2" onclick="toggleRelay('r2_fan')"><div class="rt">R2: Kipas Exhaust</div><div class="rs" id="rs2">OFF</div></button>
      <button class="rbtn" id="rb3" onclick="toggleRelay('r3_water_pump')"><div class="rt">R3: Pompa Air Minum</div><div class="rs" id="rs3">OFF</div></button>
      <button class="rbtn" id="rb4" onclick="toggleRelay('r4_light')"><div class="rt">R4: Lampu Fotoperiod</div><div class="rs" id="rs4">OFF</div></button>
    </div>
  </div>
</div>

<div id="secSet" class="hidden">
  <div class="card">
    <div class="ctitle"><span>Koneksi Wi-Fi Rumah & Cloud banuamanu.id</span></div>
    <div class="row"><span>Status Wi-Fi Rumah (STA)</span><strong id="staInfo">--</strong></div>
    <label>Nama Wi-Fi Rumah 2.4 GHz (SSID)</label>
    <input type="text" id="inSsid" placeholder="Kosongkan jika mode offline/lokal">
    <label>Password Wi-Fi Rumah</label>
    <input type="password" id="inPass" placeholder="Kosongkan jika tidak mengubah">
    <div class="chk">
      <input type="checkbox" id="inCloud" style="width:18px;height:18px">
      <span>Aktifkan kirim data otomatis ke <b>banuamanu.id</b></span>
    </div>
    <label>Device ID (dari banuamanu.id)</label>
    <input type="text" id="inDevId">
    <label>API Key Perangkat</label>
    <input type="text" id="inApiKey">
  </div>

  <div class="card">
    <div class="ctitle"><span>Kalibrasi Tangki & Ambang Batas Otomatis</span></div>
    <div class="grid2">
      <div><label>Jarak Penuh 100% (cm)</label><input type="number" step="0.5" id="inTFull"></div>
      <div><label>Jarak Kosong 0% (cm)</label><input type="number" step="0.5" id="inTEmp"></div>
      <div><label>Kipas ON (°C)</label><input type="number" step="0.5" id="inFanOn"></div>
      <div><label>Embun ON (°C)</label><input type="number" step="0.5" id="inMistOn"></div>
      <div><label>Batas Max RH Embun (%)</label><input type="number" step="1" id="inMistRh"></div>
      <div><label>Gas Waspada (ADC)</label><input type="number" step="50" id="inGasW"></div>
    </div>
    <button class="btn btn-pri" onclick="saveSettings()">Simpan Pengaturan ke ESP32</button>
  </div>
</div>

<div class="toast" id="toast">Tersimpan!</div>

<script>
let lastState = null, cfgLoaded = false;

function showTab(t){
  document.getElementById('secMon').classList.toggle('hidden', t!=='mon');
  document.getElementById('secSet').classList.toggle('hidden', t!=='set');
  document.getElementById('tabMon').classList.toggle('active', t==='mon');
  document.getElementById('tabSet').classList.toggle('active', t==='set');
}
function toast(msg){
  const el=document.getElementById('toast'); el.textContent=msg; el.style.display='block';
  setTimeout(()=>el.style.display='none', 2400);
}
function fmt(v, d=1, suf=''){ return (v===null||v===undefined||isNaN(v)) ? 'ERR' : Number(v).toFixed(d)+suf; }
function setBadge(id, txt, cls){ const el=document.getElementById(id); el.textContent=txt; el.className='badge '+cls; }

async function poll(){
  try{
    const r = await fetch('/api/status', {cache:'no-store'});
    if(!r.ok) throw new Error();
    const d = await r.json();
    lastState = d;

    setBadge('liveBadge','LIVE','b-ok');
    setBadge('ardBadge', d.arduino_online?'ARD: OK':'ARD: NO ACK', d.arduino_online?'b-ok':'b-bad');
    document.getElementById('devMeta').textContent = `${d.device_id} • v${d.firmware_version} • Up ${Math.floor(d.uptime_sec/60)}m`;

    // Smart Hotspot Timer Bar
    const apBar = document.getElementById('apBar');
    if(d.network && d.network.ap_active){
      apBar.style.display='flex';
      const s = d.network.ap_remaining_sec || 0;
      const m = Math.floor(s/60), rs = s%60;
      document.getElementById('apTimer').textContent = `Sisa ${m}m ${rs}d (${d.network.ap_clients} HP)`;
    } else {
      apBar.style.display='none';
    }

    document.getElementById('avgT').textContent = fmt(d.climate.coop_avg_temp_c,1);
    document.getElementById('avgH').textContent = fmt(d.climate.coop_avg_humidity_pct,1);
    document.getElementById('thiVal').textContent = fmt(d.climate.thi,1);
    const ts = d.climate.thermal_status || '--';
    setBadge('thStatus', ts, ts==='NYAMAN'?'b-ok':(ts==='WASPADA'?'b-warn':'b-bad'));
    document.getElementById('deltaT').textContent = 'Delta Suhu: ' + fmt(d.climate.temp_gradient_c,1,' °C');

    const z = d.dht_zones || [];
    for(let i=0;i<4;i++){
      const o = z[i] || {};
      document.getElementById(`z${i+1}t`).textContent = o.ok ? fmt(o.temp_c,1,'°C') : 'PUTUS';
      document.getElementById(`z${i+1}h`).textContent = o.ok ? fmt(o.humidity_pct,0,'%') : '--';
    }

    const ds = d.waterproof_probe;
    document.getElementById('dsTemp').textContent = ds.ok ? fmt(ds.temp_c,2,' °C') + (ds.temp_c>27?' (Hangat!)':'') : 'TIDAK TERDETEKSI';
    document.getElementById('gasInfo').textContent = `${d.gas.adc_ema} ADC (${fmt(d.gas.voltage_v,2,' V')})`;
    const gs = d.gas.status;
    setBadge('gasBadge', gs, gs==='AMAN'?'b-ok':(gs==='BAHAYA'?'b-bad':'b-warn'));

    const wp = d.water.level_pct;
    document.getElementById('watPct').textContent = wp!==null ? fmt(wp,1,'%') : 'SENSOR ERR';
    document.getElementById('watBar').style.width = (wp!==null ? Math.max(0,Math.min(100,wp)) : 0) + '%';
    document.getElementById('watCm').textContent = fmt(d.water.distance_cm,1,' cm');
    document.getElementById('fltSt').textContent = d.water.float_full ? 'PENUH (AKTIF)' : 'Normal / Tidak Aktif';

    const fBox = document.getElementById('faultBox');
    const rBtn = document.getElementById('btnResetFault');
    if(d.water.pump_fault){
      fBox.style.display='block';
      fBox.textContent = 'DARURAT POMPA AIR: ' + (d.water.fault_reason||'LOCKOUT') + ' — Cek tangki sumber & selang, lalu tekan Reset.';
      rBtn.classList.remove('hidden');
    } else { fBox.style.display='none'; rBtn.classList.add('hidden'); }

    document.getElementById('modeBtn').textContent = 'MODE: ' + d.mode;
    ['r1_misting','r2_fan','r3_water_pump','r4_light'].forEach((k,idx)=>{
      const on = !!d.relays[k];
      document.getElementById('rb'+(idx+1)).classList.toggle('on', on);
      document.getElementById('rs'+(idx+1)).textContent = on ? 'MENYALA (ON)' : 'MATI (OFF)';
    });

    document.getElementById('staInfo').textContent = d.network.sta_connected
      ? `Tersambung (${d.network.sta_ip}, RSSI ${d.wifi_rssi} dBm)` : 'Belum tersambung';
    if(!cfgLoaded && d.config){
      cfgLoaded = true;
      document.getElementById('inSsid').value = d.network.sta_ssid || '';
      document.getElementById('inCloud').checked = !!d.config.cloud_enabled;
      document.getElementById('inDevId').value = d.device_id || '';
      document.getElementById('inApiKey').value = d.config.api_key_masked || '';
      document.getElementById('inTFull').value = d.config.tank_full_cm;
      document.getElementById('inTEmp').value = d.config.tank_empty_cm;
      document.getElementById('inFanOn').value = d.config.fan_temp_on;
      document.getElementById('inMistOn').value = d.config.mist_temp_on;
      document.getElementById('inMistRh').value = d.config.mist_max_rh;
      document.getElementById('inGasW').value = d.config.gas_warn_adc;
    }
  }catch(e){ setBadge('liveBadge','PUTUS','b-bad'); }
}

async function sendCtrl(payload){
  try{
    const r = await fetch('/api/control', {method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)});
    if(r.ok){ toast('Perintah dikirim!'); poll(); }
  }catch(e){ toast('Gagal kirim perintah'); }
}
async function apAction(act){
  try{
    const r = await fetch('/api/ap', {method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:act})});
    if(r.ok){ toast(act==='off'?'Hotspot dimatikan (hemat daya)!':'Hotspot diperpanjang +5 menit!'); poll(); }
  }catch(e){ toast('Gagal ubah status AP'); }
}
function toggleMode(){ if(!lastState) return; sendCtrl({mode: lastState.mode==='AUTO'?'MANUAL':'AUTO'}); }
function toggleRelay(key){
  if(!lastState) return;
  if(lastState.mode!=='MANUAL'){ toast('Ubah MODE ke MANUAL dulu!'); return; }
  const obj={manual_relays:{}}; obj.manual_relays[key]=!lastState.relays[key]; sendCtrl(obj);
}
async function saveSettings(){
  const payload = {
    sta_ssid: document.getElementById('inSsid').value.trim(),
    sta_pass: document.getElementById('inPass').value,
    cloud_enabled: document.getElementById('inCloud').checked,
    device_id: document.getElementById('inDevId').value.trim(),
    api_key: document.getElementById('inApiKey').value.trim(),
    tank_full_cm: parseFloat(document.getElementById('inTFull').value),
    tank_empty_cm: parseFloat(document.getElementById('inTEmp').value),
    fan_temp_on: parseFloat(document.getElementById('inFanOn').value),
    mist_temp_on: parseFloat(document.getElementById('inMistOn').value),
    mist_max_rh: parseFloat(document.getElementById('inMistRh').value),
    gas_warn_adc: parseInt(document.getElementById('inGasW').value, 10)
  };
  try{
    const r = await fetch('/api/settings', {method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)});
    if(r.ok){ toast('Pengaturan tersimpan!'); document.getElementById('inPass').value=''; poll(); }
    else toast('Gagal menyimpan!');
  }catch(e){ toast('Koneksi gagal!'); }
}

poll();
setInterval(poll, 2000);
</script>
</body>
</html>
)rawliteral";

#endif // WEB_UI_H
