<div align="center">

# BanuaManu Smart Layer Coop

**Sistem IoT Kandang Ayam Petelur Pintar Skala Rumahan (Dual-MCU ESP32 + Arduino Safety Controller)**

[![Firmware CI](https://github.com/Qhiran11/IoTKandangAyam/actions/workflows/firmware-ci.yml/badge.svg)](https://github.com/Qhiran11/IoTKandangAyam/actions/workflows/firmware-ci.yml)
[![Repo Quality](https://github.com/Qhiran11/IoTKandangAyam/actions/workflows/repo-quality.yml/badge.svg)](https://github.com/Qhiran11/IoTKandangAyam/actions/workflows/repo-quality.yml)
[![Platform](https://img.shields.io/badge/MCU-ESP32%20%2B%20Arduino-00979D?logo=espressif&logoColor=white)](#arsitektur-sistem)
[![ECAD](https://img.shields.io/badge/ECAD-KiCad%207%2B-314CB0?logo=kicad&logoColor=white)](3dDesign/Kandang_Ayam_IoT_KiCad/)
[![Web](https://img.shields.io/badge/Platform-banuamanu.id-2E7D32)](https://www.banuamanu.id/)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

[Fitur Utama](#fitur-utama) •
[Arsitektur](#arsitektur-sistem) •
[Peta Pin](#peta-pin-final-v20) •
[Mulai Cepat](#mulai-cepat) •
[Dokumentasi](#indeks-dokumentasi) •
[Portal Riset](RISET.md)

</div>

---

**BanuaManu Smart Layer Coop (`IoTKandangAyam` v2.0)** adalah sistem otomasi dan pemantauan iklim mikro kandang ayam petelur skala pribadi/rumahan (*urban backyard smart layer coop*) yang dirancang **Offline-First**, terlindungi untuk beban listrik AC 220V/DC 12V, dan terintegrasi langsung ke platform web **[https://www.banuamanu.id/](https://www.banuamanu.id/)**.

---

## Fitur Utama

| Subsistem | Implementasi Teknis v2.0 |
| :--- | :--- |
| **Iklim Mikro 4 Titik & THI** | 4x sensor suhu waterproof **DS18B20** (3 zona kandang *fault-tolerant* + 1 suhu air minum/luar), **DHT22 (Modul PCB V182)**, serta perhitungan **THI (*Temperature-Humidity Index*)** standar unggas tropis. |
| **Staged Cooling & Anti-Sauna** | Kipas Exhaust (`R2`) aktif duluan berbasis hysteresis Suhu/THI/RH/Gas, diikuti **Pulse Misting** (`R1`, 12 dtk ON / 180 dtk OFF) dengan **RH Interlock (< 75%)** untuk mencegah efek sauna & lonjakan amonia. |
| **Air Minum Anti-Banjir & Anti-Kering** | Ultrasonik waterproof **JSN-SR04T** dengan **Median Filter 7 sampel**, hysteresis 25%–85%, dukungan **Magnetic Float Switch**, deteksi *dry-run* 25 detik, dan timeout darurat 60 detik (`PUMP_FAULT`). |
| **Fotoperiod Otomatis (NTP)** | Penjadwalan lampu LED (`R4`) berbasis waktu **NTP** untuk menjaga total cahaya **14–16 jam/hari** (05:00–20:30) demi kestabilan produksi telur (*Hen-Day Production*). |
| **Pemantauan Gas Amonia / Bau** | Sensor **MQ-135 / MQ-137** pada `ADC1` (`GPIO 32`, bebas konflik Wi-Fi) dengan *16x oversampling*, *Exponential Moving Average* (EMA), dan *preheat* 60 detik. |
| **Fail-Safe Dual-MCU** | **Arduino Heartbeat Watchdog 30 detik** + **AVR WDT 4 detik** + **ESP32 Task WDT 30 detik** + cutoff durasi pompa independen + proteksi **MCB 2A**, **RC Snubber**, **Flyback 1N5408**, dan **3x Voltage Divider 1k/2k**. |
| **Plug-and-Play ke `banuamanu.id`** | Setup Wi-Fi & ID Kandang lewat **WiFiManager Captive Portal**, tetap berjalan mandiri saat internet putus, serta sinkronisasi **HTTPS Single-Roundtrip** (telemetri + *remote config*). |

---

## Arsitektur Sistem

```mermaid
flowchart TB
    subgraph L1["Layer 1 — Akuisisi Sensor Kandang"]
        direction LR
        DS["4x DS18B20 Waterproof<br/>D4, D18, D19, D21"]
        DHT["DHT22 / PCB V182<br/>D33"]
        GAS["Gas MQ-135 / MQ-137<br/>D32 via 1k/2k Div"]
        US["JSN-SR04T + Float<br/>D25, D26, D27"]
    end

    subgraph L2["Layer 2 — Edge Controller (Offline-First)"]
        direction LR
        ESP["ESP32 Main Controller<br/>WiFiManager • NTP • THI<br/>Median/EMA • HTTPS Client"]
        ARD["Arduino Safety Controller<br/>Mega 2560 / Uno<br/>AVR WDT 4s • Heartbeat 30s"]
        ESP <-->|"UART2 9600 bps<br/>SET/ACK + Heartbeat"| ARD
    end

    subgraph L3["Layer 3 — Aktuator & Proteksi Listrik"]
        direction LR
        R1["R1: Pompa Mist 12V<br/>+ Flyback 1N5408"]
        R2["R2: Kipas Exhaust<br/>+ RC Snubber AC"]
        R3["R3: Pompa Minum 12V<br/>+ Flyback + Float"]
        R4["R4: Lampu Fotoperiod<br/>+ RC Snubber AC"]
    end

    subgraph L4["Layer 4 — Platform Web banuamanu.id"]
        direction LR
        API["REST API HTTPS<br/>POST /api/v1/telemetry"]
        WEB["Dashboard Pemilik & Alert<br/>Grafik • Remote Config • HDP"]
        API <--> WEB
    end

    L1 --> ESP
    ARD --> L3
    ESP <-->|"HTTPS JSON (20 dtk)"| API
```

---

## Peta Pin Final (v2.0)

| Komponen / Fungsi | ESP32 Dev Module | Arduino Mega 2560 | Arduino Uno | Proteksi Wajib |
| :--- | :---: | :---: | :---: | :--- |
| **4x DS18B20 Waterproof** | `D4, D18, D19, D21` | — | — | Pull-up `4.7 kΩ` dicabang ke `+3.3V` |
| **DHT22 (Modul PCB V182)** | `D33` | — | — | `#define DHT_SENSOR_TYPE DHT22` (`+`, `out`, `-`) |
| **Sensor Gas MQ (AO)** | `D32` (`ADC1`) | — | — | **Voltage Divider `1kΩ / 2kΩ`** |
| **Ultrasonik TRIG / ECHO** | `D25` / `D26` | — | — | **Voltage Divider `1kΩ / 2kΩ`** di `ECHO` (5V) |
| **Float Switch / Reset Wi-Fi** | `D27` / `D14` | — | — | `INPUT_PULLUP` ke `GND` |
| **UART ESP32 ↔ Arduino** | `D16 (RX2)` / `D17 (TX2)` | `18 (TX1)` / `19 (RX1)` | `11 (TX)` / `10 (RX)` | **Voltage Divider `1kΩ / 2kΩ`** (`TX Ard → D16`) |
| **Relay 1–4 (`R1–R4`)** | *(via UART)* | `22, 23, 24, 25` | `7, 6, 5, 4` | **Flyback `1N5408`** (DC) & **RC Snubber** (AC) |

> [!WARNING]
> Jangan menyalakan listrik **AC 220V** sebelum menyelesaikan **Checklist Pra-Penyalaan** pada [`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md) dan membaca kebijakan keselamatan di [`SECURITY.md`](SECURITY.md).

---

## Struktur Repositori

| Folder / File | Deskripsi |
| :--- | :--- |
| [`firmware_v2/ESP32_MainController/`](firmware_v2/ESP32_MainController/) | **Firmware ESP32 modular (8 file `.ino`):** `ESP32_MainController.ino` + modul `01`–`07`, `config.h`, dan `secrets.h.example`. |
| [`firmware_v2/Arduino_RelayController/`](firmware_v2/Arduino_RelayController/) | **Firmware Arduino Safety Controller:** mendukung Arduino Mega 2560 (`Serial1`) dan Arduino Uno (`SoftwareSerial`). |
| [`3dDesign/Kandang_Ayam_IoT_KiCad/`](3dDesign/Kandang_Ayam_IoT_KiCad/) | Skema rangkaian **KiCad 7+** (`kicad_pro`, `kicad_sch`), BOM v1.0, dan panduan impor. |
| [`docs/`](docs/) | Dokumentasi teknis lengkap (`01`–`04`) serta daftar komponen [`BOM_v2_Lengkap.csv`](docs/BOM_v2_Lengkap.csv). |
| [`.github/`](.github/) | Workflow GitHub Actions (`firmware-ci`, `repo-quality`, `release`), Issue Forms, PR Template, `CODEOWNERS`, & Dependabot. |
| [`Esp32_1/`](Esp32_1/) & [`ArduinoUno/`](ArduinoUno/) | Arsip kode prototipe awal v1.0 (*legacy*). |

<details>
<summary><strong>Lihat rincian modul <code>firmware_v2/ESP32_MainController/</code></strong></summary>

```text
firmware_v2/ESP32_MainController/
├── ESP32_MainController.ino   # Entry point: struct, global, setup() & loop()
├── config.h                   # Peta pin, ambang batas, & loader secrets.h
├── secrets.h.example          # Template kredensial lokal (salin -> secrets.h)
├── 01_system_storage.ino      # Hardware Task Watchdog & NVS Preferences
├── 02_wifi_time.ino           # WiFiManager Captive Portal, reset Wi-Fi & NTP
├── 03_sensors.ino             # 4x DS18B20, DHT22, Gas MQ, Ultrasonik & THI
├── 04_automation.ino          # Logika otomatis ayam petelur & safety interlocks
├── 05_relays_uart.ino         # Eksekutor relay Dual-MCU UART2 / Single-ESP32
├── 06_telemetry_api.ino       # HTTPS Telemetry & Remote Config (banuamanu.id)
└── 07_cli_diagnostics.ino     # Diagnostik Serial Monitor & perintah CLI
```

</details>

---

## Mulai Cepat

### 1. Clone Repositori & Siapkan Kredensial Lokal

```bash
git clone https://github.com/Qhiran11/IoTKandangAyam.git
cd IoTKandangAyam

# Salin template rahasia lokal (file secrets.h otomatis diabaikan Git)
cp firmware_v2/ESP32_MainController/secrets.h.example firmware_v2/ESP32_MainController/secrets.h
```

Isi `DEVICE_ID`, `DEVICE_API_KEY`, dan password hotspot pada `secrets.h` menggunakan token dari akun `https://www.banuamanu.id/`.

### 2. Instal Board & Library di Arduino IDE 2.x

Tambahkan Board Manager **ESP32 by Espressif Systems**, lalu instal library berikut melalui *Library Manager*:
- `OneWire` (Paul Stoffregen)
- `DallasTemperature` (Miles Burton)
- `DHT sensor library` + `Adafruit Unified Sensor` (Adafruit)
- `ArduinoJson` (Benoit Blanchon — mendukung v6 & v7)
- `WiFiManager` (tzapu)

### 3. Upload Firmware Dual-MCU

1. **Arduino Safety Controller:** Buka [`Arduino_RelayController.ino`](firmware_v2/Arduino_RelayController/Arduino_RelayController.ino), pilih `BOARD_ARDUINO_MEGA` atau `BOARD_ARDUINO_UNO`, lalu **Upload**.
2. **ESP32 Main Controller:** Buka [`ESP32_MainController.ino`](firmware_v2/ESP32_MainController/ESP32_MainController.ino) (seluruh tab `01`–`07` otomatis ikut terbuka), sesuaikan `GMT_OFFSET_SEC` dan tinggi tangki di [`config.h`](firmware_v2/ESP32_MainController/config.h), lalu **Upload** ke **ESP32 Dev Module**.
3. **Verifikasi:** Buka Serial Monitor (`115200 bps`, *Newline*) lalu ketik `STATUS`, atau sambungkan HP ke hotspot **`BanuaManu-Coop-Setup`** untuk konfigurasi Wi-Fi rumah tangga.

---

## Indeks Dokumentasi

| Dokumen | Cakupan Utama |
| :--- | :--- |
| [`RISET.md`](RISET.md) | Profil riset resmi untuk portal **Inovasi & Riset UKM Robotech Tadulako**. |
| [`docs/01_ANALISIS_DAN_RENCANA_MATANG.md`](docs/01_ANALISIS_DAN_RENCANA_MATANG.md) | Audit proyek v1.0, standar biologis ayam petelur (THI, fotoperiod, amonia), arsitektur v2.0, dan roadmap 6 fase. |
| [`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md) | Keselamatan AC/DC, wiring, instalasi firmware, kalibrasi sensor, panduan pengguna rumah, troubleshooting, & SOP. |
| [`docs/03_SPESIFIKASI_API_BANUAMANU.md`](docs/03_SPESIFIKASI_API_BANUAMANU.md) | Kontrak REST API `POST /api/v1/telemetry`, payload JSON, skema database SQL, dashboard, dan aturan notifikasi. |
| [`docs/04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md`](docs/04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md) | Panduan Git, pengaturan GitHub (Branch Protection, Labels, Secrets), CI/CD Actions, dan rilis biner otomatis. |
| [`docs/BOM_v2_Lengkap.csv`](docs/BOM_v2_Lengkap.csv) | Bill of Materials v2.0 lengkap (elektronika, proteksi, plumbing, mekanik kandang) beserta estimasi biaya. |
| [Dokumentasi Teknis v1.0 (PDF)](Dokumentasi%20Teknis%20Pengembangan%20Proyek%20IoT%20Kandang%20Ayam%20%28ESP32%20%26%20Arduino%29.pdf) | Arsip dokumentasi teknis awal v1.0 dan log penemuan protokol DHT11 V182. |

---

## Roadmap

- [x] **v1.0 — Prototipe Awal:** Skema KiCad v1, uji parsial sensor DS18B20/DHT(V182)/MQ, komunikasi UART awal.
- [x] **v2.0 — Arsitektur Produksi Rumahan:** Firmware ESP32 modular multi-tab, Arduino Safety Controller ber-Watchdog, JSN-SR04T + anti-dry-run, Pulse Misting + RH interlock, Fotoperiod NTP, spesifikasi API `banuamanu.id`, serta GitHub CI/CD.
- [ ] **v2.1 — Upgrade Hardware Lapangan:** Revisi skema KiCad v2 (jalur ultrasonik, Float Switch, Flyback `1N5408`), uji *burn-in* 72 jam, dan validasi produksi telur (HDP).
- [ ] **v3.0 — Produksi Komersial:** PCB kustom Single-ESP32, sensor SHT31 PTFE & MQ-137, Mini UPS 12V, dan HTTPS OTA Update.

---

## Kontribusi, Keamanan & Lisensi

- **Kontribusi:** [`CONTRIBUTING.md`](CONTRIBUTING.md) & [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md)
- **Keamanan & Keselamatan Listrik:** [`SECURITY.md`](SECURITY.md)
- **Riwayat Perubahan:** [`CHANGELOG.md`](CHANGELOG.md)
- **Lisensi:** [MIT License](LICENSE)
