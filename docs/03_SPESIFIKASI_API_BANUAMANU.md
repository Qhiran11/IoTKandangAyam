# Spesifikasi Integrasi Website & REST API — `https://www.banuamanu.id/` (Revisi v2.1)

Dokumen ini menjadi kontrak teknis resmi antara **Firmware ESP32 (`ESP32_MainController v2.1 — 4x DHT11 + 1x DS18B20`)** dan **Tim Backend / Frontend Website `https://www.banuamanu.id/`**. Format payload JSON ini juga identik dengan endpoint lokal `GET http://192.168.4.1/api/status` pada dashboard HP.

---

## 1. Arsitektur Komunikasi (Hemat Memori & Tahan Gangguan)

Untuk kestabilan jangka panjang pada mikrokontroler ESP32, komunikasi dirancang menggunakan pola **Single-Roundtrip Telemetry + Config Piggyback**:
1. Setiap **20 detik**, ESP32 mengirim seluruh data sensor & status aktuator melalui **`POST https://www.banuamanu.id/api/v1/telemetry`**.
2. Server `banuamanu.id` memvalidasi token perangkat, menyimpan data ke database, mengevaluasi notifikasi (WA/Telegram/Web Alert), lalu langsung **mengembalikan konfigurasi/perintah terbaru pada JSON Response** di koneksi HTTPS yang sama!
3. **Keuntungan:** Menghemat 50% jumlah TLS Handshake pada ESP32 (RAM lebih stabil, bebas fragmentasi heap), serta perintah dari dashboard (ubah mode Manual/Auto, ubah threshold suhu, reset fault pompa) dieksekusi kandang maksimal dalam ≤20 detik.

---

## 2. Autentikasi & Header Wajib

Setiap permintaan dari ESP32 menyertakan header berikut:
```http
POST /api/v1/telemetry HTTP/1.1
Host: www.banuamanu.id
Content-Type: application/json
Authorization: Bearer <DEVICE_API_KEY>
X-Device-ID: BM-COOP-001
```
- **Keamanan Backend:** Simpan hash API Key per `device_id` di tabel `devices`. Tolak dengan `401 Unauthorized` jika token tidak cocok atau perangkat dinonaktifkan. Terapkan rate-limit ringan (misal maks. 12 request/menit per device).

---

## 3. Kontrak Endpoint Utama: `POST /api/v1/telemetry`

### 3.1 Contoh Request Payload (Dikirim oleh ESP32 v2.1)
```json
{
  "device_id": "BM-COOP-001",
  "firmware_version": "2.1.0-banuamanu",
  "sensor_profile": "4xDHT11_1xDS18B20",
  "uptime_sec": 14820,
  "wifi_rssi": -62,
  "mode": "AUTO",
  "arduino_online": true,
  "dht_zones": [
    { "zone": "zone1_left",       "pin": 33, "ok": true, "temp_c": 27.6, "humidity_pct": 65.0 },
    { "zone": "zone2_mid",        "pin": 18, "ok": true, "temp_c": 28.2, "humidity_pct": 66.5 },
    { "zone": "zone3_right",      "pin": 19, "ok": true, "temp_c": 28.8, "humidity_pct": 68.0 },
    { "zone": "zone4_top_or_out", "pin": 21, "ok": true, "temp_c": 28.4, "humidity_pct": 66.0 }
  ],
  "waterproof_probe": {
    "role": "drinking_water",
    "pin": 4,
    "ok": true,
    "temp_c": 24.12
  },
  "climate": {
    "coop_avg_temp_c": 28.3,
    "coop_max_temp_c": 28.8,
    "temp_gradient_c": 1.2,
    "coop_avg_humidity_pct": 66.4,
    "coop_max_humidity_pct": 68.0,
    "thi": 77.7,
    "thermal_status": "HEAT_STRESS"
  },
  "gas": {
    "adc_raw": 642,
    "adc_ema": 638,
    "voltage_v": 0.51,
    "preheating": false,
    "status": "AMAN"
  },
  "water": {
    "distance_cm": 31.2,
    "level_pct": 79.3,
    "float_full": false,
    "pump_fault": false,
    "fault_reason": ""
  },
  "relays": {
    "r1_misting": false,
    "r2_fan": true,
    "r3_water_pump": false,
    "r4_light": false
  }
}
```
> **Catatan Nilai `null`:** Jika suatu sensor sedang rusak/terputus, ESP32 mengirimkan `null` (bukan `-127.0` atau `NaN`) agar grafik di website tidak rusak dan backend bisa langsung menampilkan indikator **"Sensor Putus"**.

### 3.2 Contoh Response Payload (Dikembalikan oleh Server `banuamanu.id`)
Status HTTP: `200 OK`
```json
{
  "status": "ok",
  "server_time": "2026-12-15T13:30:00+08:00",
  "commands": {
    "reset_water_fault": false
  },
  "config": {
    "mode": "AUTO",
    "manual_relays": {
      "r1_misting": false,
      "r2_fan": false,
      "r3_water_pump": false,
      "r4_light": false
    },
    "fan_temp_on": 28.0,
    "fan_temp_off": 26.5,
    "mist_temp_on": 30.0,
    "mist_max_rh": 75.0,
    "mist_on_sec": 12,
    "mist_cooldown_sec": 180,
    "gas_warn_adc": 1500,
    "gas_danger_adc": 2400,
    "tank_full_cm": 25.0,
    "tank_empty_cm": 55.0,
    "water_low_pct": 25.0,
    "water_high_pct": 85.0
  }
}
```
> **Catatan Penting `commands.reset_water_fault`:** Jika pemilik menekan tombol "Reset Fault Pompa" di dashboard, server mengirim `"reset_water_fault": true` **satu kali saja**, lalu otomatis mereset flag di database kembali ke `false` setelah ESP32 menerima respons `200 OK`.

---

## 4. Rancangan Skema Database (PostgreSQL / MySQL)

```sql
-- 1. Tabel Perangkat Kandang (Mendukung banyak pemilik rumah / multi-tenant!)
CREATE TABLE devices (
    id              BIGSERIAL PRIMARY KEY,
    device_id       VARCHAR(40) UNIQUE NOT NULL,    -- contoh: 'BM-COOP-001'
    owner_user_id   BIGINT NOT NULL,                -- relasi ke tabel users banuamanu.id
    coop_name       VARCHAR(100) NOT NULL,          -- contoh: 'Kandang Belakang Rumah'
    hen_count       INT DEFAULT 4,                  -- jumlah ayam petelur (untuk hitung HDP)
    api_key_hash    VARCHAR(255) NOT NULL,
    config_json     JSONB NOT NULL,                 -- menyimpan setpoint & mode AUTO/MANUAL
    pending_cmd_json JSONB DEFAULT '{}',            -- misal {"reset_water_fault": true}
    last_seen_at    TIMESTAMP WITH TIME ZONE,
    is_active       BOOLEAN DEFAULT TRUE,
    created_at      TIMESTAMP WITH TIME ZONE DEFAULT NOW()
);

-- 2. Tabel Log Telemetri v2.1 (4x DHT11 Suhu+RH + 1x DS18B20 Waterproof)
CREATE TABLE telemetry_logs (
    id              BIGSERIAL PRIMARY KEY,
    device_id       VARCHAR(40) NOT NULL REFERENCES devices(device_id),
    recorded_at     TIMESTAMP WITH TIME ZONE DEFAULT NOW(),
    dht1_temp       REAL,
    dht1_hum        REAL,
    dht2_temp       REAL,
    dht2_hum        REAL,
    dht3_temp       REAL,
    dht3_hum        REAL,
    dht4_temp       REAL,
    dht4_hum        REAL,
    ds18_water_temp REAL,
    temp_avg        REAL,
    temp_delta      REAL,
    hum_avg         REAL,
    thi             REAL,
    thermal_status  VARCHAR(20),
    gas_adc         INT,
    gas_status      VARCHAR(20),
    water_dist_cm   REAL,
    water_pct       REAL,
    water_fault     BOOLEAN DEFAULT FALSE,
    r1_misting      BOOLEAN,
    r2_fan          BOOLEAN,
    r3_water_pump   BOOLEAN,
    r4_light        BOOLEAN,
    arduino_online  BOOLEAN,
    wifi_rssi       INT
);
CREATE INDEX idx_telemetry_dev_time ON telemetry_logs (device_id, recorded_at DESC);

-- 3. Tabel Catatan Produksi Telur Harian (Fitur Unggulan Ayam Petelur!)
CREATE TABLE egg_production_logs (
    id              BIGSERIAL PRIMARY KEY,
    device_id       VARCHAR(40) NOT NULL REFERENCES devices(device_id),
    log_date        DATE NOT NULL,
    eggs_collected  INT NOT NULL DEFAULT 0,
    broken_eggs     INT NOT NULL DEFAULT 0,
    feed_gram       INT,
    notes           TEXT,
    UNIQUE(device_id, log_date)
);

-- 4. Tabel Riwayat Peringatan / Alert
CREATE TABLE device_alerts (
    id              BIGSERIAL PRIMARY KEY,
    device_id       VARCHAR(40) NOT NULL REFERENCES devices(device_id),
    alert_type      VARCHAR(40) NOT NULL, -- HEAT_STRESS, GAS_DANGER, WATER_FAULT, DEVICE_OFFLINE, SENSOR_FAULT
    severity        VARCHAR(15) NOT NULL, -- INFO, WARNING, CRITICAL
    message         TEXT NOT NULL,
    is_resolved     BOOLEAN DEFAULT FALSE,
    created_at      TIMESTAMP WITH TIME ZONE DEFAULT NOW()
);
```

---

## 5. Rekomendasi Desain Dashboard & Alerting (`https://www.banuamanu.id/`)

### 5.1 Komponen Utama Halaman Dashboard Pemilik Kandang
1. **Header Status Perangkat:** Badge `ONLINE` (hijau jika `last_seen_at < 60 detik`) / `OFFLINE` (merah jika > 2 menit), indikator kekuatan sinyal Wi-Fi (`RSSI`), status Arduino (`OK` / `NO_ACK`), dan tombol ganti mode **`AUTO` / `MANUAL`**.
2. **Kartu Ringkasan KPI (4 Kartu Utama):**
   - **Iklim Kandang:** Suhu Rata-Rata (°C), Kelembapan (%), Nilai **THI**, dan badge `NYAMAN / WASPADA / HEAT STRESS`.
   - **Peta Panas 4 Titik:** Tampilan visual 4 titik (`Zona Kiri`, `Tengah`, `Kanan`, `Air Minum`) + peringatan jika `gradient_delta_c > 3.0°C` (sirkulasi udara tidak merata) atau `zone4_water_c > 27°C` (air minum kepanasan!).
   - **Kualitas Udara / Amonia:** Gauge ADC + status `AMAN / WASPADA / BAHAYA`.
   - **Tangki Air Minum:** Visual tangki berisi air (`0–100%`), status pompa, dan tombol **"Reset Pompa"** bila muncul `pump_fault`.
3. **Panel Status & Kontrol Aktuator (4 Kartu):** `Penyemprot Embun (R1)`, `Kipas Exhaust (R2)`, `Pompa Air Minum (R3)`, dan `Lampu Fotoperiod (R4)` — tombol toggle aktif bila mode diset ke `MANUAL`.
4. **Grafik Historis (24 Jam / 7 Hari):** Grafik multi-garis Suhu vs Kelembapan vs THI, serta grafik Level Air Minum (pemilik bisa melihat pola minum ayam harian — jika grafik air minum mendadak datar, itu tanda awal ayam sakit!).
5. **Jurnal Telur Harian & Korelasi Iklim (*Killer Feature* BanuaManu!):** Form input cepat jumlah telur harian → sistem menghitung **HDP% (`jumlah telur / jumlah ayam × 100%`)** dan menampilkan grafik perbandingan HDP vs rata-rata THI/suhu mingguan!

### 5.2 Aturan Notifikasi Otomatis (Cron / Event Server -> WhatsApp / Telegram / Web Push)
| Kondisi Pemicu | Tingkat | Contoh Pesan ke Pemilik Rumah |
|---|---|---|
| `last_seen_at > 5 menit` | CRITICAL | *"⚠️ Kandang BM-COOP-001 OFFLINE >5 menit! Cek listrik PLN atau Wi-Fi rumah Anda."* |
| `thermal_status == 'HEAT_STRESS'` bertahan >10 menit | CRITICAL | *"🌡️ Peringatan Heat Stress! Suhu 31.2°C (THI 81). Pastikan kipas & air embun lancar."* |
| `gas.status == 'BAHAYA'` bertahan >5 menit | CRITICAL | *"💨 Gas Amonia Tinggi terdeteksi! Segera periksa kebersihan baki kotoran kandang."* |
| `water.pump_fault == true` | CRITICAL | *"💧 Pompa Air Minum terkunci otomatis (Dry-Run/Timeout)! Cek tangki sumber & selang."* |
| `water.level_pct < 15%` | WARNING | *"💧 Air minum hampir habis (12%)! Periksa pengisian otomatis."* |
| `arduino_online == false` | CRITICAL | *"🔌 Modul Relay Arduino tidak merespons ESP32! Periksa sambungan box panel."* |
| Salah satu sensor bernilai `null` >5 menit | WARNING | *"🔧 Sensor Suhu Zona 2 / DHT / Ultrasonik tidak terbaca. Cek kabel sensor."* |

> **Tips Anti-Spam Notifikasi:** Terapkan *cooldown alert* minimal 30 menit untuk jenis peringatan yang sama agar WhatsApp/Telegram pemilik tidak dibanjiri pesan berulang.
