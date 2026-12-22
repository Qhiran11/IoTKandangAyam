# Panduan Utama FIX (Master Guidebook) — BanuaManu Smart Layer Coop (`Firmware v4.1 RTOS`)

> **Status Dokumen:** **SATU-SATUNYA ACUAN FIX UTAMA** untuk perakitan, peta pin, upload firmware, pengoperasian HP Localhost, integrasi website `https://www.banuamanu.id/`, failsafe, dan perawatan harian.
> *(Dokumen `02` dan skema visual di `hardware/schematics/` masih menyimpan peta pin UART v2.1 lama; untuk wiring aktual Anda, **selalu ikuti peta pin FIX pada Bagian 2 dokumen ini!**)*

---

## 1. File Firmware Aktif & Syarat Library

| Komponen | File Utama | Status Upload |
| :--- | :--- | :--- |
| **ESP32 Main Controller (Wajib)** | [`firmware_v4/ESP32_MainController/ESP32_MainController.ino`](../firmware_v4/ESP32_MainController/ESP32_MainController.ino) (`v4.1.0` Dual-Core FreeRTOS) | **Upload ke ESP32 Dev Module** |
| **Arduino Uno (Eksisting)** | [`ArduinoUno/ArduinoUno.ino`](../ArduinoUno/ArduinoUno.ino) | **Tidak wajib re-upload** (100% langsung jalan!) |
| **Arduino Uno Safety (Opsional)** | [`firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino`](../firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino) | Opsional *drop-in upgrade* (pin & protokol sama persis, tambah AVR WDT 4s + Heartbeat 30s + Cutoff Pompa 90s) |

- **4 Library Arduino IDE:** `OneWire`, `DallasTemperature`, `DHT sensor library` (+ `Adafruit Unified Sensor`), dan `ArduinoJson` (v6/v7). *(FreeRTOS, WiFi, WebServer, DNSServer, Preferences sudah bawaan ESP32 Core.)*
- **Sakelar 1 Baris Serial Monitor ON/OFF:** Buka [`config.h`](../firmware_v4/ESP32_MainController/config.h) baris 13:
  - ON: `#define ENABLE_SERIAL_DEBUG`
  - OFF: `// #define ENABLE_SERIAL_DEBUG` *(menghapus seluruh kode Serial dari kompilasi, 0 beban CPU!)*
- **Kredensial Rahasia (Opsional):** Salin [`secrets.h.example`](../firmware_v4/ESP32_MainController/secrets.h.example) → `secrets.h` (atau langsung isi lewat Browser HP di tab **Jaringan & Web**!).

---

## 2. Peta Pin FIX 100% Akurat (ESP32 + Arduino Uno)

Seluruh pin sensor & UART2 di bawah ini **100% mengikuti konfigurasi hardware teruji di `Esp32_1`** tanpa satu pun pin yang digeser:

| Subsistem / Komponen | Pin ESP32 | Pin Arduino Uno | Proteksi & Catatan Wajib |
| :--- | :---: | :---: | :--- |
| **4× Sensor Suhu/RH DHT22 (PCB V182)** | `D33, D18, D19, D21` | — | VCC `+3.3V`, kabel ≤ 1.5–2 m, lindungi dari percikan misting. |
| **1× DS18B20 Waterproof** | `D4` | — | **1× Resistor Pull-Up `4.7 kΩ`** dicabang dari `D4` ke `+3.3V` (bukan diseri!). |
| **1× Sensor Gas MQ (AO)** | `D32` *(ADC1)* | — | **Voltage Divider `1 kΩ & 2 kΩ`** (`5V → 3.33V`). Bebas konflik Wi-Fi. |
| **1× Sensor Ultrasonik Air Minum** | `D25` (TRIG), `D26` (ECHO) | — | **Voltage Divider `1 kΩ & 2 kΩ`** pada pin `ECHO` (jika sensor 5V). |
| **Float Switch Pelampung (Opsional)** | `D27` | — | `INPUT_PULLUP` ke `GND` (`LOW` = Penuh). Aktifkan di Web HP jika dipasang. |
| **Push Button Smart Localhost** | **`D14`** | — | Kaki 1 ke `D14`, kaki 2 ke `GND` (`INPUT_PULLUP` internal). |
| **LED Status & Peringatan Sensor** | **`D23`** | — | **Wajib Resistor seri `220–330 Ω`**: `D23 → R → (+) LED → (-) GND`. |
| **Komunikasi UART2 (`9600 bps`)** | **`D17` (`RX2`), `D16` (`TX2`)** | **`Pin 1` (`TX`), `Pin 0` (`RX`)** | **`D16 (TX2) → Pin 0 (RX Uno)`**; **`Pin 1 (TX Uno) → Divider 1k/2k → D17 (RX2)`**. *(Cabut kabel Pin 0/1 saat upload Uno!)* |
| **Relay 1–4 (`R1..R4`, Active LOW)** | — | `Pin 7 (R1)`, `Pin 6 (R2)`, `Pin 5 (R3)`, `Pin 4 (R4)` | Default: `R1=Mist`, `R2=Kipas`, `R3=Pompa Air`, `R4=Lampu`. **Bisa ditukar bebas di Web HP!** |
| **Pin Kosong Aman (Cadangan)** | `D22`, `D13` *(Output)*; `VP/VN/D34/D35` *(Input)* | — | Bebas *strapping boot*, siap ekspansi masa depan (mis. buzzer/I2C). |

---

## 3. Keselamatan Kelistrikan AC/DC & Wiring Pengaman

1. **Cabut listrik PLN 220V** sebelum menyentuh kabel mana pun.
2. **MCB 1P 2A wajib di jalur Fasa (L):** Cek dengan tespen kabel yang menyala, masukkan ke MCB 2A sebelum menuju PSU 12V & terminal `COM` relay beban AC 220V.
3. **Buck Converter 12V → 5V:** Ukur dengan multimeter tepat **`5.00V DC`** sebelum menyambung ESP32/Arduino.
4. **Kapasitor Penyangga Anti-Lag Wi-Fi (Sangat Disarankan):** Pasang kapasitor elektrolit **`470 µF – 1000 µF / 16V`** paralel dengan keramik **`100 nF`** sedekat mungkin dengan pin `5V/VIN` & `GND` ESP32 untuk meredam lonjakan arus `300–450 mA` saat Hotspot AP aktif.
5. **Dioda Flyback `1N5408` pada Pompa DC 12V (Mist & Air Minum):** Pasang paralel terbalik di terminal pompa (**garis putih/katoda ke `+12V`**, anoda ke `GND`).
6. **RC Snubber pada Beban AC 220V (Kipas AC / Lampu AC):** Pasang paralel pada terminal `COM–NO` relay.
7. **Common Ground (GND):** Satukan semua GND (PSU 12V, Buck 5V, ESP32, Arduino Uno, Modul Relay, semua sensor).
8. **Skema 3 Jalur Pembagi Tegangan (`1 kΩ` & `2 kΩ`) & Pull-Up DS18B20:**
   ```text
   [3x Voltage Divider 5V -> 3.33V untuk Gas AO->D32, ECHO->D26, TX Uno Pin 1->D17]
   Sinyal 5V ----[ 1 kOhm ]----+---- Pin Input ESP32 (D32 / D26 / D17)
                               |
                           [ 2 kOhm ]
                               |
                              GND

   [DS18B20 Waterproof pada D4 — Pull-Up Dicabang]
   Merah -> +3.3V | Hitam -> GND | Kuning ----+---- D4 ESP32
                                              |
                                         [ 4.7 kOhm ]
                                              |
                                           +3.3V ESP32

   [Push Button D14 & LED Peringatan D23]
   ESP32 D14 ---------------- [ Push Button ] ---------------- GND
   ESP32 D23 ---- [ 220-330 Ohm ] ---- (+) LED (-) ----------- GND
   ```

---

## 4. Arsitektur Dual-Core FreeRTOS (Zero-Lag), Smart Timer 60 dtk & Pola LED

### 4.1 Kenapa `v4.1` Bebas Freeze & Lag saat Localhost Aktif?
- **CORE 0 (Jaringan):** Menjalankan driver Wi-Fi, **`LocalWebTask`** (HTTP Port 80 + DNS Captive Portal + Smart Timer), dan **`CloudSyncTask`** (HTTPS `banuamanu.id` yang otomatis jeda saat AP aktif melayani HP).
- **CORE 1 (Real-Time Kandang):** Menjalankan pembacaan sensor bergiliran (*staggered state machine*: 1 DHT per `600 ms`, 1 ping ultrasonik per `65 ms`, **0 `delay()` blocking**), evaluasi otomatisasi & failsafe tiap `500 ms`, **antrean UART2 non-blocking** (`25 ms` via `millis()`), tombol `D14`, LED `D23`, dan CLI non-blocking.
- **Keamanan Antar-Core:** Seluruh data bersama memakai struktur *zero-heap* yang dilindungi Mutex `xStateMutex` (`< 0.2 ms` waktu kunci) dan `xNvsMutex`.
- **Web HP Super Ringan:** Monitoring hanya mengambil **`GET /api/live`** (~750 B dari cache RAM), sedangkan 42 variabel **`GET /api/config`** hanya dimuat 1× saja. Saat berpindah ke Tab **Variabel Kontrol** atau **Jaringan & Web**, polling otomatis berhenti!

### 4.2 Cara Menggunakan Localhost HP (Smart Timer 60 Detik + Mode Hemat)
1. Saat boot normal, Localhost **MATI** (`0` beban RF).
2. **Tekan singkat Push Button `D14` (`0.05–4.5 dtk`):** Hotspot **`BanuaManu-Coop-001`** (password default **`banuamanu123`**) menyala dan **LED `D23` menyala SOLID**.
3. Hubungkan Wi-Fi HP ke `BanuaManu-Coop-001` → buka browser ke **`http://192.168.4.1`**.
4. **Smart Timer 60 Detik:** Selama Anda aktif mengetuk, menggulir, mengubah angka, atau menyimpan di web HP, timer otomatis di-reset kembali ke **60 detik** (batas keras 15 menit/sesi). Begitu Anda berhenti berinteraksi selama 60 detik (atau klik **`Matikan AP`**), Hotspot mati otomatis!
5. **Mode Baca Web di Tab Monitor:**
   - **Auto (3 dtk):** Pembaruan otomatis ringan via `/api/live`.
   - **Mode Hemat:** `0` polling latar belakang — gunakan tombol **`Baca Sekarang`** (1× baca) atau tekan & tahan **`Tahan: Pantau Cepat`** (`1.2 dtk` selama ditahan, langsung berhenti saat jari dilepas!).
6. **Reset Wi-Fi Rumah:** Tahan Push Button `D14` **≥ 5 detik**.

### 4.3 Arti 5 Pola Indikator LED (`D23`)
| Pola LED `D23` | Arti Sistem |
| :--- | :--- |
| **Kedip cepat 2× saat nyala** | Self-test fisik LED normal. |
| **MATI** | Localhost OFF & seluruh sensor/sistem sehat. |
| **NYALA SOLID** | Localhost ON (Smart Timer aktif) & seluruh sensor sehat. |
| **SOLID + kedip singkat (`800/200 ms`)** | Localhost ON, sekaligus menandakan ada peringatan sensor/sistem (cek banner web HP). |
| **KEDIP PERINGATAN 1 Hz (`500/500 ms`)** | Localhost OFF & ada sensor tidak terbaca (`DHT1–4`, `DS18B20`, `Ultrasonik`, atau Arduino No-ACK). |
| **KEDIP CEPAT DARURAT (`150/150 ms`)** | **FAILSAFE KRITIS:** Semua suhu mati (`ALL_TEMP_LOST`), pompa terkunci (`PUMP_FAULT`), panas ekstrem (`THI ≥ 78 / T ≥ 32°C`), atau gas bahaya (`GAS_DANGER`). |

---

## 5. Daftar 42 Variabel Dinamis Tanpa Hardcode & Flexible Relay Mapping

Seluruh 42 parameter berikut dapat diubah dari Web HP (`Tab Variabel Kontrol` & `Tab Jaringan & Web`), tersimpan permanen di NVS (`banuamanu40`), dan divalidasi ketat oleh `sanitizeConfigStruct()`:

| Grup | Variabel (`JSON Key`) | Default | Batas Validasi Aman |
| :--- | :--- | :---: | :--- |
| **1. Tangki Air & Pompa (10)** | `tank_full_cm`, `tank_empty_cm`, `us_min_valid_cm`, `water_low_pct`, `water_high_pct`, `pump_max_run_sec`, `pump_dryrun_sec`, `pump_max_per_hr`, `us_enabled`, `use_float_switch` | `25 / 55 / 10 cm`, `25% / 85%`, `60 / 25 dtk`, `6/jam`, `ON / OFF` | `empty > full + 5 cm`, `high ≥ low + 10%`, `dryrun ≤ max - 2` |
| **2. Kipas Exhaust (6)** | `fan_temp_on/off`, `fan_thi_on/off`, `fan_rh_on/off` | `28.0/26.5°C`, `72/70`, `80/74%` | Wajib hysteresis `OFF < ON` |
| **3. Misting / Embun (5)** | `mist_temp_on/off`, `mist_max_rh`, `mist_on_sec`, `mist_cooldown_sec` | `30.0/28.5°C`, `75%`, `12/180 dtk` | `OFF ≤ ON - 0.5°C`, `RH 50–90%`, `on 3–45s`, `cd 30–900s` |
| **4. Sensor Gas MQ (4)** | `gas_enabled`, `gas_safe_adc`, `gas_warn_adc`, `gas_danger_adc` | `ON`, `1200 / 1500 / 2500` | Bertingkat `+100` (`100–4050`) |
| **5. Kalibrasi & Peran Suhu (5)** | `dht_temp_offset`, `dht_hum_offset`, `dht4_inside_coop`, `ds18_in_coop_avg`, `water_temp_warn_c` | `0.0°C`, `0.0%`, `ON`, `OFF`, `27.0°C` | Offset `±5°C` / `±20%`, air `20–38°C` |
| **6. Lampu Fotoperiod & Waktu (6)** | `light_enabled`, `light_morn_start/end`, `light_eve_start/end`, `gmt_offset_hr` | `ON`, `05:00–06:30`, `17:30–20:30`, `+8 WITA` | `00:00–23:59`, `UTC -12..+14` |
| **7. Channel Relay Fleksibel (4)** | **`ch_mist`, `ch_fan`, `ch_water`, `ch_light`** | **`1, 2, 3, 4`** (`R1..R4`) | **Permutasi unik `1..4`** (anti-duplikat!) |
| **8. Sistem, Smart AP & API (9)** | `manual_timeout_min`, `ap_duration_sec`, `telemetry_sec`, `cloud_enabled`, `api_url`, `device_id`, `api_key`, `sta_ssid`, `sta_pass` | `30 mnt`, `60 dtk`, `20 dtk`, `OFF`, `banuamanu.id` | AP `30–600s`, tel `10–300s`, manual `0–240m` |

> **Aturan Keselamatan Tukar Channel Relay:** Anda bebas menukar `R1..R4` di Web HP, namun pastikan terminal fisik yang dipilih memiliki proteksi listrik sesuai bebannya (Pompa 12V DC butuh Dioda Flyback `1N5408`; Kipas/Lampu AC 220V butuh MCB 2A + RC Snubber). Tombol **Reset Default Pabrik** memulihkan seluruh ambang & channel ke `R1..R4` tanpa menghapus Wi-Fi & API Key.

---

## 6. Integrasi Website `https://www.banuamanu.id/` (Arsitektur REST API)

- **Website `banuamanu.id` = Server Penyedia REST API (Pemilik Restoran); ESP32 = Client HTTP POST (Pelanggan).**
- **Aktivasi dari HP:** Buka Tab **Jaringan & Web** → isi **SSID & Password Wi-Fi rumah** → centang **Aktifkan Kirim Data HTTPS** → isi **URL API**, **Device ID**, dan **API Key** → **Simpan**.
- **Format Request:** `POST https://www.banuamanu.id/api/v1/telemetry` dengan header `Content-Type: application/json`, `Authorization: Bearer <API_KEY>`, `X-Device-ID: <DEVICE_ID>`, dan body JSON (`dht_zones`, `waterproof_probe`, `climate`, `gas`, `water`, `relays` termasuk `ch_mist..ch_light`, dan `health`).
- **Format Response (`200 OK`):** JSON berisi `commands.reset_water_fault` dan `config` parsial (kontrak lengkap & skema database SQL lihat [`03_SPESIFIKASI_API_BANUAMANU.md`](03_SPESIFIKASI_API_BANUAMANU.md) dan [`06_ANALISIS_V4_FAILSAFE_DAN_UPGRADE.md`](06_ANALISIS_V4_FAILSAFE_DAN_UPGRADE.md)).

---

## 7. Failsafe Profesional 8-Lapis (Safe-State Ayam Petelur)

**Safe State Bawaan:** **`Mist = OFF` | `Kipas = PAKSA ON` | `Pompa Air = OFF` | `Lampu = OFF`**
1. **Lapis 1 (Plausibility & Slew-Rate Sensor):** Tolak `-127°C/85°C` DS18B20, tolak glitch lonjakan DHT `>8°C`, Median-7 Ultrasonik, EMA Gas + preheat 60 dtk, fallback suhu ke DS18B20 jika 4 DHT rusak.
2. **Lapis 2 (Dual-MCU Watchdog):** ESP32 Task WDT `30 dtk` (+ opsional `Arduino_RelaySafetyUno.ino`: AVR WDT `4 dtk`, Heartbeat Loss `30 dtk → Kipas ON / Pompa OFF`, Hard Cutoff `R3 90 dtk` & `R1 45 dtk`).
3. **Lapis 3 (Safe-State & Proteksi Aktuator):** All-temp-lost → Kipas PAKSA ON + Mist OFF; Anti-Chatter `10 dtk`; Pump Power Interlock (`Mist` & `Pompa Air` tak pernah ON bersamaan); Anti-Bocor Pipa (`pump_max_per_hr`); Dry-Run `25 dtk` + Max Runtime `60 dtk` + Float Override `D27`; RH Interlock Mist `<75%`.
4. **Lapis 4 (Auto-Fallback Manual):** Mode `MANUAL` otomatis kembali ke `AUTO` setelah `30 menit` idle (batas keras manual Mist `30 dtk` & Pompa `60 dtk` tetap berlaku).
5. **Lapis 5 (Sanitasi Input NVS):** `sanitizeConfigStruct()` mengunci seluruh 42 variabel dan mencegah channel relay kembar.
6. **Lapis 6 (Boot/Brownout Diagnostics & LED `D23`):** `esp_reset_reason()` + counter abnormal reset di NVS + 12-bit `FaultBits`.
7. **Lapis 7 (Offline-First & Cloud Backoff):** Kontrol 100% lokal saat internet mati + *exponential backoff* (`15s → 300s`) + Cloud jeda otomatis saat AP melayani HP.
8. **Lapis 8 (Proteksi Elektrikal Fisik):** MCB 2A, Flyback `1N5408`, RC Snubber, 3× Divider `1k/2k`, Kapasitor `470–1000 µF`.

---

## 8. Kalibrasi Cepat, Troubleshooting & SOP Pemeliharaan

- **Jika sensor Gas atau Ultrasonik belum dipasang:** Cukup matikan centang **`Aktifkan Sensor Gas MQ`** / **`Aktifkan Sensor Ultrasonik`** di Tab **Variabel Kontrol** HP → LED `D23` langsung berhenti berkedip peringatan palsu!
- **Kalibrasi Tangki Air:** Pasang ultrasonik → kosongkan tangki ke batas minimum, catat `Jarak (cm)` di Tab Monitor → masukkan ke `tank_empty_cm`; isi hingga batas penuh (pastikan `≥ us_min_valid_cm`), catat `Jarak (cm)` → masukkan ke `tank_full_cm` → klik Simpan.
- **Kalibrasi Offset Suhu:** Bandingkan bacaan rata-rata DHT22 dengan termometer acuan, masukkan selisihnya ke `dht_temp_offset` (`-5..+5°C`).
- **Perintah Serial Monitor (`115200 bps`, saat `ENABLE_SERIAL_DEBUG` ON):** `STATUS` | `JSON` | `AP_ON` | `AP_OFF` | `PAUSE` | `RESET_FAULT` | `FACTORY` | `SEND_NOW`.
- **SOP Perawatan:** Harian (cek telur, air minum & dashboard) • 2–3 Hari (bersihkan baki kotoran + sekam/zeolit) • Mingguan (bersihkan filter misting, muka ultrasonik & jaring kipas) • Bulanan (kuras tangki air & cek kekencangan baut terminal listrik).

---

## 9. Hasil Verifikasi Kompilasi (`firmware_v4` v4.1.0 RTOS)

| Target Firmware | Board FQBN | Mode | Status | Flash | RAM / SRAM |
| :--- | :--- | :--- | :---: | :---: | :---: |
| [`firmware_v4/ESP32_MainController`](../firmware_v4/ESP32_MainController/ESP32_MainController.ino) | `esp32:esp32:esp32` | `ENABLE_SERIAL_DEBUG` **ON** | **PASS (0 error)** | `1.055.397 B` (80%) | `50.260 B` (15%, free `277.420 B`) |
| [`firmware_v4/ESP32_MainController`](../firmware_v4/ESP32_MainController/ESP32_MainController.ino) | `esp32:esp32:esp32` | `ENABLE_SERIAL_DEBUG` **OFF** | **PASS (0 error)** | `1.047.429 B` (79%, hemat `7.968 B`) | `50.092 B` (15%, free `277.588 B`) |
| [`firmware_v4/Arduino_RelaySafetyUno`](../firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino) | `arduino:avr:uno` | Opsional Safety Uno (`Pin 0/1`) | **PASS (0 error)** | `3.478 B` (10%) | `307 B` (14%, free `1.741 B`) |

*(Sakelar `ENABLE_SERIAL_DEBUG` di [`config.h`](../firmware_v4/ESP32_MainController/config.h) dibiarkan **ON** secara default agar Anda bisa memantau Serial Monitor lebih dulu, dan otomatis jeda saat Hotspot AP sedang melayani HP.)*
