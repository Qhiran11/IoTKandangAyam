# Analisis & Panduan Upgrade Firmware v4.0/v4.1 — Fleksibilitas Tanpa Hardcode, Push Button + LED Peringatan, Integrasi API Website & Failsafe Profesional 8-Lapis

> **Catatan v4.1 (Dual-Core FreeRTOS):** Untuk panduan praktis terpadu terbaru (termasuk **Dual-Core FreeRTOS anti-lag**, **Smart Timer 60 detik**, **Flexible Relay Mapping `R1–R4`**, dan **peta pin FIX** dalam 1 dokumen), lihat **[`docs/00_PANDUAN_UTAMA_FIX_V4.md`](00_PANDUAN_UTAMA_FIX_V4.md)**.

Dokumen ini melengkapi panduan sebelumnya ([`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md) dan [`docs/03_SPESIFIKASI_API_BANUAMANU.md`](03_SPESIFIKASI_API_BANUAMANU.md)) khusus untuk **Firmware v4.0 / v4.1**:
- ESP32 Main Controller: [`firmware_v4/ESP32_MainController/ESP32_MainController.ino`](../firmware_v4/ESP32_MainController/ESP32_MainController.ino)
- Arduino Uno Safety Relay Controller (opsional drop-in upgrade): [`firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino`](../firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino)

---

## 1. Penjelasan Koneksi Website & Arsitektur API (`banuamanu.id` vs `.ino`)

### 1.1 Apakah sudah tertulis di Guidebook?
**Ya, sudah tertulis pada dua dokumen:**
1. **Panduan Pengguna (Cara Menghubungkan lewat HP):** [`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md) pada **Bagian D.2** (*Menghubungkan ke Wi-Fi Rumah & Website `https://www.banuamanu.id/`*).
2. **Kontrak Teknis REST API & Database Backend:** [`docs/03_SPESIFIKASI_API_BANUAMANU.md`](03_SPESIFIKASI_API_BANUAMANU.md) (endpoint, header autentikasi, contoh JSON request/response, skema SQL, dan aturan alert).

### 1.2 Di Bagian Mana pada Kode ESP32 (`.ino`)?
Pada `firmware_v4/ESP32_MainController/`:
- **Alamat URL, Device ID & API Key default:** [`config.h`](../firmware_v4/ESP32_MainController/config.h) (`DEFAULT_API_URL`, `DEVICE_ID`, `DEVICE_API_KEY`, `DEFAULT_TELEMETRY_SEC`) — di v4.0 **semuanya juga bisa diubah langsung lewat Browser HP** tanpa upload ulang!
- **Pemicu jadwal kirim berkala + Exponential Backoff:** [`02_wifi_time.ino`](../firmware_v4/ESP32_MainController/02_wifi_time.ino) di fungsi `maintainHotspotAndWiFi()`.
- **Penyusun JSON & Pengirim HTTPS `POST` + Penerima Balasan Server:** [`06_telemetry_api.ino`](../firmware_v4/ESP32_MainController/06_telemetry_api.ino) pada 3 fungsi:
  1. `buildTelemetryJson(bool includeLocalConfig)` — merakit data sensor, relay, dan kesehatan failsafe ke format JSON.
  2. `sendTelemetryAndSyncConfig()` — mengirim `HTTPS POST` ke `cfg.apiUrl` dengan header `Authorization: Bearer <api_key>` dan `X-Device-ID`.
  3. `processServerResponse(const String& payload)` — membaca balasan JSON `200 OK` dari website untuk mengeksekusi perintah jarak jauh (misalnya ubah mode `AUTO`/`MANUAL`, ubah ambang batas, atau `reset_water_fault`).

### 1.3 API Itu dari Website atau dari `.ino`? (Analogi Restoran)
**Analogi Anda 100% tepat!**
- **Website `https://www.banuamanu.id/` = Pemilik Restoran & Pelayan (REST API Server).**
  Website-lah yang **menyediakan** alamat endpoint (`POST /api/v1/telemetry`), menentukan format data yang diterima, menerbitkan `DEVICE_ID` & `API_KEY`, memvalidasi token, menyimpan ke database, serta menyiapkan balasan perintah dari dashboard pengguna.
- **ESP32 (`.ino`) = Pelanggan (HTTP Client).**
  ESP32 tidak membuat API cloud; ESP32 hanya **mengikuti aturan format API** yang disediakan oleh backend `banuamanu.id`, lalu mengirim paket JSON secara berkala (default setiap 20 detik) via Wi-Fi rumah (mode `STA`).
- *(Catatan: Satu-satunya server yang ada di dalam ESP32 hanyalah **Local Web Server Port 80** untuk layar HP lokal `http://192.168.4.1`, yang berbeda dari API cloud `banuamanu.id`.)*

### 1.4 Format API & Penulisan Pengiriman Data (v4.0)

#### A. Header HTTP yang Dikirim ESP32
```http
POST /api/v1/telemetry HTTP/1.1
Host: www.banuamanu.id
Content-Type: application/json
Authorization: Bearer <API_KEY_DARI_BANUAMANU>
X-Device-ID: BM-COOP-001
```

#### B. Body JSON Request (ESP32 → Website `banuamanu.id`)
```json
{
  "device_id": "BM-COOP-001",
  "firmware_version": "4.0.0-banuamanu",
  "sensor_profile": "4xDHT22_1xDS18B20",
  "uptime_sec": 3600,
  "wifi_rssi": -61,
  "mode": "AUTO",
  "arduino_online": true,
  "dht_zones": [
    { "zone": "zone1_left",       "pin": 33, "ok": true, "temp_c": 27.5, "humidity_pct": 66.0 },
    { "zone": "zone2_mid",        "pin": 18, "ok": true, "temp_c": 28.1, "humidity_pct": 67.2 },
    { "zone": "zone3_right",      "pin": 19, "ok": true, "temp_c": 28.6, "humidity_pct": 68.0 },
    { "zone": "zone4_top_or_out", "pin": 21, "ok": true, "temp_c": 28.0, "humidity_pct": 66.5 }
  ],
  "waterproof_probe": {
    "role": "drinking_water",
    "pin": 4,
    "ok": true,
    "temp_c": 24.50
  },
  "climate": {
    "coop_avg_temp_c": 28.1,
    "coop_max_temp_c": 28.6,
    "temp_gradient_c": 1.1,
    "coop_avg_humidity_pct": 66.9,
    "coop_max_humidity_pct": 68.0,
    "thi": 77.6,
    "thermal_status": "WASPADA"
  },
  "gas": {
    "enabled": true,
    "adc_raw": 620,
    "adc_ema": 618,
    "voltage_v": 0.50,
    "preheating": false,
    "status": "AMAN"
  },
  "water": {
    "enabled": true,
    "distance_cm": 32.0,
    "level_pct": 76.7,
    "float_full": false,
    "pump_fault": false,
    "fault_reason": "",
    "cycles_this_hr": 1
  },
  "relays": {
    "r1_misting": false,
    "r2_fan": true,
    "r3_water_pump": false,
    "r4_light": false
  },
  "health": {
    "fault_mask": 0,
    "fault_summary": "OK",
    "critical": false,
    "sensor_warning": false,
    "last_reset": "POWERON",
    "boot_count": 4,
    "abnormal_resets": 0
  }
}
```

#### C. Body JSON Response (Website `banuamanu.id` → ESP32, HTTP `200 OK`)
```json
{
  "status": "ok",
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
    "tank_full_cm": 25.0,
    "tank_empty_cm": 55.0,
    "water_low_pct": 25.0,
    "water_high_pct": 85.0,
    "fan_temp_on": 28.0,
    "fan_temp_off": 26.5,
    "mist_temp_on": 30.0,
    "mist_max_rh": 75.0,
    "mist_on_sec": 12,
    "mist_cooldown_sec": 180,
    "gas_warn_adc": 1500,
    "gas_danger_adc": 2500,
    "pump_max_run_sec": 60,
    "light_morn_start": 300,
    "light_morn_end": 390,
    "light_eve_start": 1050,
    "light_eve_end": 1230
  }
}
```
> **Catatan untuk Tim Website:** Field di dalam `config` bersifat parsial/opsional — ESP32 hanya memperbarui field yang dikirim (tidak `null`), otomatis memvalidasinya dengan `sanitizeConfig()`, dan menyimpannya ke NVS.

---

## 2. Analisis Variabel Dinamis v4.0 (Zero Hardcode via Localhost HP)

Dalam kandang rumahan yang fleksibel, dimensi tangki air, iklim lokasi (dataran rendah vs pegunungan), merek/offset sensor, kelengkapan sensor saat tahap uji, hingga domain/API key website dapat berubah kapan saja. Jika masih di-*hardcode* di `.ino`, pengguna harus selalu membawa laptop dan *re-upload* Arduino IDE.

Pada **Firmware v4.0**, **38 parameter operasional** dipindahkan ke **NVS Flash ESP32** (`namespace: "banuamanu40"`) dan dapat diubah langsung lewat **Localhost HP (`http://192.168.4.1`)** pada tab **Variabel Kontrol** dan **Jaringan & Web**:

| Grup | Variabel (`JSON Key`) | Default Pabrik | Batas Validasi Aman (`sanitizeConfig`) | Alasan Wajib Dinamis |
| :--- | :--- | :---: | :---: | :--- |
| **1. Tangki Air & Pompa (10)** | `tank_full_cm` | `25.0 cm` | `5.0 – 150.0 cm` | Ukuran ember/tandon tiap rumah berbeda. |
| | `tank_empty_cm` | `55.0 cm` | `> tank_full + 5 cm` s.d. `200 cm` | Kedalaman tangki berbeda-beda. |
| | `us_min_valid_cm` | `10.0 cm` | `2.0 – 40.0 cm` | Menyesuaikan *blind-zone* HC-SR04 (~5–10 cm) vs JSN-SR04T (~20 cm). |
| | `water_low_pct` / `water_high_pct` | `25%` / `85%` | `5–70%` / `low+10%..98%` | Mengatur seberapa cepat pompa mulai & berhenti mengisi. |
| | `pump_max_run_sec` / `pump_dryrun_sec` | `60 dtk` / `25 dtk` | `10–300 dtk` / `8..(max-2) dtk` | Tangki lebih besar butuh waktu isi lebih lama. |
| | `pump_max_per_hr` | `6 siklus/jam` | `1 – 30` | Batas deteksi kebocoran pipa/nipple per jam. |
| | `us_enabled` / `use_float_switch` | `true` / `false` | `bool` | Bisa matikan sementara jika sensor belum dipasang agar tidak memicu false alarm LED! |
| **2. Kipas Exhaust R2 (6)** | `fan_temp_on` / `fan_temp_off` | `28.0` / `26.5 °C` | `20–40°C` / `OFF ≤ ON-0.5°C` | Menyesuaikan iklim kota & umur ayam (pullet vs layer). |
| | `fan_thi_on` / `fan_thi_off` | `72.0` / `70.0` | `65–85` / `OFF ≤ ON-1.0` | Penyesuaian sensitivitas *heat stress* tropis. |
| | `fan_rh_on` / `fan_rh_off` | `80%` / `74%` | `60–95%` / `OFF ≤ ON-2%` | Musim hujan butuh ventilasi pengering sekam lebih agresif. |
| **3. Misting / Embun R1 (5)** | `mist_temp_on` / `mist_temp_off` | `30.0` / `28.5 °C` | `24–42°C` / `OFF ≤ ON-0.5°C` | Menyesuaikan suhu puncak siang di lokasi rumah. |
| | `mist_max_rh` | `75%` | `50 – 90%` | Proteksi anti-sauna agar kandang tidak terlalu basah. |
| | `mist_on_sec` / `mist_cooldown_sec` | `12 dtk` / `180 dtk` | `3–45 dtk` / `30–900 dtk` | Menyesuaikan jumlah & debit *nozzle* embun. |
| **4. Sensor Gas MQ (4)** | `gas_enabled` | `true` | `bool` | Dapat dimatikan sementara jika sensor MQ belum terpasang. |
| | `gas_safe_adc` / `gas_warn_adc` / `gas_danger_adc` | `1200` / `1500` / `2500` | Bertingkat `+100` (`100–4050`) | Baseline udara bersih tiap modul MQ-135/MQ-137 berbeda. |
| **5. Kalibrasi & Peran Sensor (5)** | `dht_temp_offset` / `dht_hum_offset` | `0.0 °C` / `0.0 %` | `-5..+5 °C` / `-20..+20 %` | Koreksi selisih bacaan DHT terhadap termometer standar. |
| | `dht4_inside_coop` | `true` | `bool` | Pilih apakah DHT4 (D21) dihitung dalam rata-rata kandang atau hanya pembanding udara luar. |
| | `ds18_in_coop_avg` | `false` | `bool` | Pilih apakah probe waterproof DS18B20 (D4) mengukur air minum atau ikut rata-rata suhu kandang. |
| | `water_temp_warn_c` | `27.0 °C` | `20 – 38 °C` | Batas peringatan air minum terlalu hangat (ayam malas minum). |
| **6. Fotoperiod & Waktu (6)** | `light_enabled` | `true` | `bool` | Aktif/nonaktifkan jadwal lampu otomatis. |
| | `light_morn_start/end` & `light_eve_start/end` | `05:00–06:30` & `17:30–20:30` | `00:00–23:59` (`0–1439 mnt`) | Menjaga total cahaya 14–16 jam/hari sesuai fase bertelur (tampil sebagai *time picker* `HH:MM` di HP!). |
| | `gmt_offset_hr` | `+8 (WITA)` | `-12 .. +14` (WIB/WITA/WIT) | Bisa dipakai di seluruh zona waktu Indonesia tanpa *re-flash*. |
| **7. Sistem, AP & Website (9)** | `manual_timeout_min` | `30 mnt` | `0 – 240 mnt` (`0=OFF`) | Auto-fallback dari mode MANUAL kembali ke AUTO. |
| | `ap_duration_sec` | `60 dtk` | `30 – 600 dtk` | Durasi menyala Localhost saat Push Button D14 ditekan. |
| | `telemetry_sec` | `20 dtk` | `10 – 300 dtk` | Interval kirim HTTPS ke website. |
| | `cloud_enabled`, `api_url`, `device_id`, `api_key`, `sta_ssid`, `sta_pass` | Sesuai `config.h` / `secrets.h` | URL min 10 char | Ganti Wi-Fi rumah, domain staging/produksi, atau API key langsung dari HP! |

> **Fitur Keamanan Tambahan:** Tersedia tombol **Reset Semua Ambang ke Default Pabrik** (`POST /api/factory-reset` atau ketik `FACTORY` di Serial Monitor) yang mengembalikan seluruh ambang batas kandang ke nilai aman **tanpa menghapus kredensial Wi-Fi dan API Key**.

---

## 3. Audit Pin ESP32 & Panduan Upgrade Push Button (`D14`) + LED Status/Peringatan (`D23`)

### 3.1 Audit Lengkap Pin ESP32 DevKit V1 (30-Pin) — 0 Perubahan pada Pin Fix!

| Status Pin | GPIO | Fungsi | Catatan Teknis |
| :--- | :---: | :--- | :--- |
| **FIX TERPAKAI (Sensor)** | `D33, D18, D19, D21` | 4x DHT22/V182 | Tidak diubah (sesuai `Esp32_1`). |
| **FIX TERPAKAI (Sensor)** | `D4` | 1x DS18B20 Waterproof | Pull-up `4.7 kΩ` ke `+3.3V`. |
| **FIX TERPAKAI (Sensor)** | `D32` | 1x Gas MQ AO (`ADC1`) | Divider `1k/2k`, aman saat Wi-Fi aktif. |
| **FIX TERPAKAI (Sensor)** | `D25` (TRIG), `D26` (ECHO) | 1x Ultrasonik Tangki Air | Divider `1k/2k` pada ECHO jika 5V. |
| **FIX TERPAKAI (Input)** | `D27` | Float Switch Air Penuh | `INPUT_PULLUP` ke `GND`. |
| **FIX TERPAKAI (Input)** | **`D14`** | **Push Button On-Demand Localhost** | Sudah dialokasikan & dioptimalkan di v4! |
| **FIX TERPAKAI (UART2)** | `D17` (`RX2`), `D16` (`TX2`) | Komunikasi Arduino Uno (`9600 bps`) | **100% FIX sesuai `Esp32_1.ino`!** |
| **BARU v4 (Output Aman)** | **`D23`** | **LED Indikator Localhost & Peringatan Sensor** | **Pin kosong, non-strapping, output murni!** |
| **MASIH KOSONG (Output Aman)** | `D22`, `D13` | Cadangan (mis. Buzzer aktif / I2C LCD) | Masih tersedia 2 pin output aman! |
| **MASIH KOSONG (Input-Only)** | `VP (36), VN (39), D34, D35` | Cadangan sensor analog/digital saja | Tidak bisa untuk LED/output (input-only). |
| **DILARANG / STRAPPING** | `D0, D2, D5, D12, D15, TX0(1), RX0(3), GPIO6–11` | Boot/Flash/USB Serial | Sengaja dihindari agar bebas gagal boot. |

**Kesimpulan Audit:** Masih ada ruang pin kosong yang sangat aman! Kita memakai **`D14`** (sudah fix) untuk Push Button dan **`D23`** untuk LED Indikator/Peringatan tanpa menyentuh satu pun pin sensor maupun UART2.

### 3.2 Skema Pemasangan Push Button (`D14`) & LED (`D23`)

```text
1. PUSH BUTTON ON-DEMAND LOCALHOST (Pin D14 — Active LOW, Internal Pull-Up):
   ESP32 D14 --------+-------- [ Kaki 1 Push Button ]
                     |                 |
                    GND ------ [ Kaki 2 Push Button ]
   (Tidak perlu resistor eksternal; ESP32 memakai INPUT_PULLUP internal)

2. LED INDIKATOR LOCALHOST & PERINGATAN SENSOR (Pin D23 — Active HIGH):
   ESP32 D23 ---- [ Resistor 220 Ohm s.d. 330 Ohm ] ---- (+) Kaki Panjang LED (Anoda)
                                                              |
   ESP32 GND -------------------------------------------- (-) Kaki Pendek / Sisi Datar LED (Katoda)
```
> **Wajib Resistor `220–330 Ω`:** Jangan pernah menyambung LED langsung ke pin `D23` tanpa resistor seri agar arus pin ESP32 aman di kisaran `4–6 mA` (batas aman pin GPIO ESP32 adalah `12–20 mA` kontinu).

### 3.3 Cara Kerja On-Demand Localhost (1 Menit) & Kode Pola LED (`D23`)

1. **Saat ESP32 baru menyala (Boot):** Localhost Hotspot **MATI TOTAL** (`AP_START_ON_BOOT = false`) sehingga ESP32 sangat dingin, hemat daya, dan beban RF nol.
2. **Tekan singkat Push Button `D14` (0.05 – 4.5 detik):**
   - Hotspot **`BanuaManu-Coop-001`** (`http://192.168.4.1`) menyala tepat **60 detik (1 menit)** lalu **otomatis mati kembali** sampai tombol ditekan lagi.
   - Jika sedang mengubah banyak angka di HP dan butuh tambahan waktu, tekan **`+1 Menit`** di bar biru atas browser HP (atau tekan singkat `D14` lagi; batas keras 15 menit).
3. **Tahan Push Button `D14` ≥ 5 detik:** Reset kredensial Wi-Fi rumah (`STA`) & nyalakan Localhost selama 1 menit.

| Kondisi Sistem | Pola LED pada Pin `D23` | Arti Bagi Pengguna |
| :--- | :--- | :--- |
| **Power-On Boot** | Kedip cepat 2x saat mulai | Self-test fisik memastikan LED & kabel tidak putus. |
| **Localhost OFF & Semua Sehat** | **MATI** | Kandang beroperasi normal & hemat daya. |
| **Localhost ON (1 mnt) & Semua Sehat** | **NYALA SOLID** | Hotspot `http://192.168.4.1` sedang aktif & siap diakses HP. |
| **Localhost ON + Ada Sensor Error** | **SOLID + kedip singkat** (`800ms ON / 200ms OFF`) | Localhost aktif, sekaligus memberi tanda ada peringatan di layar HP. |
| **Localhost OFF + Ada Sensor Putus / Arduino No-ACK** | **KEDIP PERINGATAN 1 Hz** (`500ms ON / 500ms OFF`) | Ada minimal 1 sensor tidak terbaca (`DHT1–4`, `DS18B20`, `Ultrasonik`, atau komunikasi Arduino). Tekan `D14` lalu cek banner kuning di HP! |
| **Localhost OFF + FAILSAFE KRITIS** | **KEDIP CEPAT DARURAT 3.3 Hz** (`150ms ON / 150ms OFF`) | Kondisi darurat: semua sensor suhu mati (`ALL_TEMP_LOST`), pompa terkunci (`PUMP_FAULT`), panas ekstrem (`THI ≥ 78 / T ≥ 32°C`), atau gas bahaya (`GAS_DANGER`). Segera cek kandang! |

---

## 4. Analisis & Implementasi Failsafe Profesional 8-Lapis (Standar FMEA)

### 4.1 Prinsip Dasar *Fail-Safe to Known Safe State* untuk Ayam Petelur
Failsafe profesional bukan sekadar "matikan semuanya jika error". Untuk makhluk hidup (*laying hens* di iklim tropis):
- **Jika Kipas mati saat sensor error di siang hari → ayam bisa mati massal akibat *heat stroke*!**
- **Jika Pompa Air atau Misting menyala terus tanpa batas → kandang banjir / efek sauna / pompa terbakar!**

Oleh karena itu, **Safe State (Kondisi Aman Bawaan)** sistem ini ditetapkan secara eksplisit:
> **`R1 (Misting) = OFF` | `R2 (Kipas Exhaust) = PAKSA ON` | `R3 (Pompa Air) = OFF` | `R4 (Lampu) = OFF`**

### 4.2 Matriks Failsafe 8-Lapis yang Diterapkan pada v4.0

| Lapis | Ruang Lingkup | Mode Kegagalan (Failure Mode) | Mitigasi Profesional di Firmware v4.0 |
| :---: | :--- | :--- | :--- |
| **1** | **Akuisisi & Plausibility Sensor** | Sensor kirim glitch (`-127°C`, `85°C`, lonjakan spike EMI, riak air ultrasonik, noise ADC MQ). | - DS18B20 tolak `-127°C` & `85°C` (*power-on glitch*) + 2x konfirmasi gagal.<br>- DHT22 *slew-rate filter*: lonjakan `>8°C` dalam 3 detik ditolak 1 siklus + 3x konfirmasi gagal.<br>- Ultrasonik: Median Filter 7 sampel + batas *blind-zone* dinamis (`us_min_valid_cm`).<br>- Gas MQ: 16x oversampling + EMA (`α=0.25`) + masa *preheat* 60 detik.<br>- *Graceful Fallback*: jika ke-4 DHT gagal, suhu otomatis turun ke probe DS18B20. |
| **2** | **Dual-MCU Independent Hardware Safety** | ESP32 *hang*, crash Wi-Fi, atau kabel UART ke Arduino Uno terputus saat pompa sedang menyala. | - **ESP32 Hardware Task Watchdog (30 detik)** (`esp_task_wdt`) mereset ESP32 otomatis jika *loop* macet.<br>- **Arduino Uno Safety Controller v4.0** (`firmware_v4/Arduino_RelaySafetyUno/` — 100% *drop-in* pin 0/1 & pin 7/6/5/4): memiliki **AVR WDT 4 detik**, **Heartbeat Watchdog 30 detik** (ESP32 kirim sync tiap 5 dtk; jika hilang >30 dtk Arduino otomatis mematikan R1/R3/R4 & **memaksa R2 Kipas ON**), serta **Independent Hard Cutoff** (`R3 > 90 dtk` & `R1 > 45 dtk`)! |
| **3** | **Safe-State Degradation & Proteksi Aktuator** | Semua sensor suhu mati; koil relay cetek-cetek (*chattering*); dua pompa nyala bareng bikin PSU drop; pipa air minum bocor; tangki sumber kering. | - **All-Temp-Lost Safe-State:** Semua suhu `NaN` → Misting dipaksa OFF, **Kipas PAKSA ON**.<br>- **Anti-Chatter Relay:** Minimum *hold time* `10 detik` untuk perubahan normal (kecuali cutoff darurat yang instan).<br>- **Pump Power Interlock:** `R1` (Mist) dan `R3` (Pompa Air) dilarang menyala bersamaan.<br>- **Leak Protection (Anti-Bocor Pipa):** Penghitung *sliding window* 1 jam (`pump_max_per_hr`, default 6x/jam) → kunci `LEAK_SUSPECTED_MAX_CYCLES`.<br>- **Dry-Run (25 dtk) + Max Runtime (60 dtk) + Float Switch (`D27`) Hardware Override** + **RH Interlock Misting (`<75%`)**. |
| **4** | **Proteksi Kesalahan Operator** | Pemilik mengubah ke mode `MANUAL` untuk uji kipas/pompa lalu lupa mengembalikan ke `AUTO`. | - **Manual Auto-Fallback:** Jika tidak ada interaksi selama `manual_timeout_min` (default **30 menit**), sistem otomatis kembali ke mode `AUTO`.<br>- Bahkan saat mode `MANUAL`, batas keras R3 Pompa (`pump_max_run_sec` + Float) dan R1 Mist (`30 detik`) tetap aktif! |
| **5** | **Validasi Input & Integritas NVS** | Pengguna salah ketik di Web HP (misal `tank_full_cm > tank_empty_cm`, atau `fan_temp_off > fan_temp_on`, atau input kosong/`NaN`). | - `sanitizeConfig()` memvalidasi & mengunci (*clamp*) seluruh 38 variabel sebelum disimpan ke NVS, mencegah *hysteresis inversion* dan pembagian nol, serta memberi notifikasi *toast* di layar HP jika ada nilai yang disesuaikan ke batas aman. |
| **6** | **Crash/Brownout Diagnostics & Indikator Fisik** | PSU drop (*brownout*) atau watchdog reset terjadi tengah malam tanpa disadari pemilik. | - `recordBootDiagnostics()` membaca `esp_reset_reason()` saat boot, mencatat `boot_count` & `abnormal_resets` ke NVS (`bm4_diag`), menyalakan flag `FAULT_RESET_ABNORMAL`, dan menampilkannya di banner Web HP, Serial Monitor, serta payload JSON `health`.<br>- 12-bit `FaultBits` menggerakkan **LED `D23`** dengan 5 pola jelas. |
| **7** | **Resiliensi Jaringan & Cloud** | Wi-Fi rumah mati atau server `banuamanu.id` sedang *down/maintenance*. | - **Offline-First:** Loop sensor, failsafe, dan kontrol relay tetap berjalan 100% lokal tiap 3 detik tanpa bergantung internet.<br>- **Exponential Backoff HTTPS:** Jika server gagal, interval tunda otomatis naik (`15s → 30s → 60s → 120s → 300s`) agar tidak memblokir CPU.<br>- **On-Demand AP 1 Menit:** Mengurangi panas & beban RF ESP32 secara drastis. |
| **8** | **Proteksi Elektrikal Fisik** | Induksi balik (*back-EMF*) pompa DC / percikan kontak kipas AC bikin ESP32 restart atau relay lengket. | - **MCB 1P 2A** (Fasa AC), **Dioda Flyback `1N5408`** (Pompa Mist & Pompa Air 12V), **RC Snubber** (beban AC 220V), **3x Voltage Divider `1kΩ/2kΩ`**, dan **Common Ground** solid (lihat [`hardware/schematics/03_Rangkaian_Proteksi_Daya_Relay_v2.1.png`](../hardware/schematics/03_Rangkaian_Proteksi_Daya_Relay_v2.1.png)). |

> **Sangat Disarankan untuk Arduino Uno Anda:** File lama [`ArduinoUno/ArduinoUno.ino`](../ArduinoUno/ArduinoUno.ino) masih belum memiliki AVR Watchdog, Heartbeat Timeout 30 detik, maupun Hard Cutoff Pompa. Karena [`firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino`](../firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino) menggunakan **pin & protokol yang 100% sama persis** (`Pin 0/1` Serial 9600 bps, `Pin 7/6/5/4` Active LOW, perintah `R1:1..R4:0`), Anda dapat langsung meng-upload file tersebut ke Arduino Uno tanpa mengubah satu kabel pun! *(Cabut sementara kabel TX/RX di Pin 0 & 1 saat proses Upload lewat USB, lalu pasang kembali.)*

---

## 5. Kompatibilitas Pin & Protokol Relay + Hasil Verifikasi Build

- **Pin ESP32 Fix:** `D33, D18, D19, D21` (4x DHT22), `D4` (DS18B20), `D32` (Gas MQ), `D25/D26` (Ultrasonik), `D27` (Float), `D14` (Push Button), `D17 (RX2)` & `D16 (TX2)` (UART2 Arduino) — **100% identik dengan `Esp32_1`**.
- **Pin Baru:** `D23` (LED Indikator & Peringatan).
- **Protokol Relay Default:** `UART_USE_ATOMIC_PROTOCOL = false` (`R1:1/R1:0 .. R4:1/R4:0` dengan jeda 25 ms) — **100% cocok** dengan `ArduinoUno.ino` maupun `Arduino_RelaySafetyUno.ino`.
- **Sakelar Serial Monitor 1 Baris:** Di [`firmware_v4/ESP32_MainController/config.h`](../firmware_v4/ESP32_MainController/config.h) baris 13 (`#define ENABLE_SERIAL_DEBUG`).

### Hasil Verifikasi Kompilasi (`arduino-cli`)

| Target Firmware | Board FQBN | Mode | Status | Flash | RAM / SRAM |
| :--- | :--- | :--- | :---: | :---: | :---: |
| `firmware_v4/ESP32_MainController` | `esp32:esp32:esp32` | `ENABLE_SERIAL_DEBUG` **ON** | **PASS (0 error)** | `1.043.093 B` (79%) | `49.808 B` (15%) |
| `firmware_v4/ESP32_MainController` | `esp32:esp32:esp32` | `ENABLE_SERIAL_DEBUG` **OFF** | **PASS (0 error)** | `1.035.825 B` (79%, hemat `7.268 B`) | `49.800 B` (15%) |
| `firmware_v4/Arduino_RelaySafetyUno` | `arduino:avr:uno` | Hardware Serial `Pin 0/1` | **PASS (0 error)** | `3.478 B` (10%) | `307 B` (14%) |

*(Catatan: Sakelar `ENABLE_SERIAL_DEBUG` pada `config.h` dikembalikan ke posisi **ON** agar Anda dapat langsung memantau Serial Monitor setelah upload.)*
