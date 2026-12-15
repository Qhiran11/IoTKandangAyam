# 🐔 BanuaManu Smart Layer Coop (`KandangAyam` IoT v2.0)

[![Firmware CI](https://github.com/Qhiran11/KandangAyam/actions/workflows/firmware-ci.yml/badge.svg)](https://github.com/Qhiran11/KandangAyam/actions/workflows/firmware-ci.yml)
[![Repo Quality](https://github.com/Qhiran11/KandangAyam/actions/workflows/repo-quality.yml/badge.svg)](https://github.com/Qhiran11/KandangAyam/actions/workflows/repo-quality.yml)
[![Release](https://img.shields.io/github/v/release/Qhiran11/KandangAyam?include_prereleases&label=version)](https://github.com/Qhiran11/KandangAyam/releases)
[![Platform](https://img.shields.io/badge/MCU-ESP32%20%2B%20Arduino%20Mega%2FUno-00979D?logo=espressif&logoColor=white)](#arsitektur-sistem)
[![Hardware](https://img.shields.io/badge/ECAD-KiCad%207%2B-314CB0?logo=kicad&logoColor=white)](3dDesign/Kandang_Ayam_IoT_KiCad/)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

Sistem **Kandang Ayam Petelur Pintar Skala Rumahan (*Modular Urban Smart Layer Coop*)** berbasis arsitektur **Dual-MCU (ESP32 + Arduino Safety Controller)** yang dirancang **Offline-First**, aman untuk listrik rumah tangga AC 220V/DC 12V, dan terintegrasi langsung dengan platform pemantauan web **[https://www.banuamanu.id/](https://www.banuamanu.id/)**.

---

## ✨ Fitur Utama v2.0

| Domain | Fitur & Keunggulan Teknis |
|---|---|
| **🌡️ Iklim Mikro Ayam Petelur** | Pemetaan suhu **4 titik DS18B20 Waterproof** (3 zona kandang *fault-tolerant* + 1 suhu air minum/luar), **DHT22 (Modul PCB V182)**, serta perhitungan **THI (*Temperature-Humidity Index*)** standar unggas tropis. |
| **💨 Pendinginan Bertingkat & Anti-Sauna** | **Staged Cooling**: Kipas Exhaust (`R2`) aktif terlebih dahulu berdasarkan hysteresis Suhu/THI/RH/Gas, dilanjutkan **Pulse Misting** (`R1`, 12 dtk ON / 180 dtk OFF) dengan **RH Interlock (<75%)** agar tidak memicu efek sauna & lonjakan amonia. |
| **💧 Air Minum Otomatis Anti-Banjir & Anti-Kering** | Sensor ultrasonik waterproof **JSN-SR04T** dengan **Median Filter 7 sampel**, hysteresis level 25%–85%, dukungan **Magnetic Float Switch**, deteksi *dry-run* 25 detik, serta timeout darurat 60 detik (`PUMP_FAULT` lockout). |
| **💡 Fotoperiod Otomatis (NTP)** | Pengaturan lampu suplemen (`R4`) berbasis jam **NTP** untuk menjaga total pencahayaan **14–16 jam/hari** (05:00–20:30) demi kestabilan produksi telur (*Hen-Day Production*). |
| **🌬️ Pemantauan Gas Amonia / Bau** | Sensor **MQ-135 / MQ-137** pada `ADC1` (`GPIO 32`, 100% aman saat Wi-Fi aktif) dengan *16x oversampling*, *Exponential Moving Average* (EMA), dan periode *preheat* 60 detik. |
| **🛡️ Fail-Safe & Keamanan Berlapis** | **Dual-MCU Heartbeat Watchdog 30 detik** + **AVR Hardware WDT 4 detik** + **ESP32 Task WDT 30 detik** + cutoff pompa independen di Arduino + proteksi hardware (**MCB 2A**, **RC Snubber**, **Dioda Flyback 1N5408**, **3x Voltage Divider 1k/2k**). |
| **🌐 Plug-and-Play ke `banuamanu.id`** | Setup Wi-Fi & ID Kandang lewat **WiFiManager Captive Portal** (tanpa ubah kode), tetap berjalan **Offline-First** saat internet putus, serta komunikasi **HTTPS Single-Roundtrip** (kirim telemetri + tarik konfigurasi remote dalam 1 request). |

---

## 🏗️ Arsitektur Sistem

```mermaid
flowchart LR
    subgraph SENSORS["Layer 1: Akuisisi Sensor"]
        DS["4x DS18B20 Waterproof\n(D4, D18, D19, D21)"]
        DHT["DHT22 / PCB V182\n(D33)"]
        GAS["Gas MQ-135 / MQ-137\n(D32 via 1k/2k Div)"]
        US["Ultrasonik JSN-SR04T\n(D25/D26) + Float (D27)"]
    end

    subgraph EDGE["Layer 2: Edge Controller (Offline-First)"]
        ESP["ESP32 Dev Module\nWiFiManager • NTP • THI\nMedian/EMA • HTTPS Client"]
        ARD["Arduino Mega 2560 / Uno\nRelay Safety Controller\nAVR WDT 4s • Heartbeat 30s"]
    end

    subgraph ACT["Layer 3: Aktuator & Proteksi"]
        R1["R1: Pompa Mist 12V DC\n(+ Flyback 1N5408)"]
        R2["R2: Kipas Exhaust\n(+ RC Snubber AC)"]
        R3["R3: Pompa Air Minum 12V DC\n(+ Flyback + Float Switch)"]
        R4["R4: Lampu Fotoperiod LED\n(+ RC Snubber AC)"]
    end

    subgraph CLOUD["Layer 4: Platform banuamanu.id"]
        API["REST API HTTPS\nPOST /api/v1/telemetry"]
        WEB["Dashboard Web & Alert\nGrafik • Remote Config • HDP"]
    end

    DS & DHT & GAS & US --> ESP
    ESP <-->|"UART2 9600 bps\nSET/ACK + Heartbeat"| ARD
    ARD --> R1 & R2 & R3 & R4
    ESP <-->|"HTTPS JSON (20 dtk)"| API
    API <--> WEB
```

---

## 📂 Struktur Repositori

```text
KandangAyam/
├── .github/
│   ├── ISSUE_TEMPLATE/                     # Form Issue terstruktur (Bug, Hardware, Feature)
│   ├── workflows/
│   │   ├── firmware-ci.yml                 # CI Build otomatis ESP32 + Arduino Uno & Mega
│   │   ├── repo-quality.yml                # Cek kredensial, YAML/JSON/CSV, link MD, pinout guard
│   │   └── release.yml                     # Build & publikasi rilis biner otomatis per tag v*
│   ├── CODEOWNERS                          # Pemilik kode otomatis untuk review PR
│   ├── PULL_REQUEST_TEMPLATE.md            # Checklist PR & keselamatan hardware
│   ├── dependabot.yml                      # Pembaruan otomatis GitHub Actions
│   └── labels.yml                          # Standar label repositori GitHub
├── firmware_v2/                            # ✅ FIRMWARE PRODUKSI v2.0 (Gunakan folder ini!)
│   ├── ESP32_MainController/               # Sketch modular multi-tab Arduino IDE / CLI
│   │   ├── ESP32_MainController.ino        # Entry point: tipe data, global, setup() & loop()
│   │   ├── config.h                        # Konfigurasi pin, threshold, & dukungan secrets.h
│   │   ├── secrets.h.example               # Template kredensial lokal (salin -> secrets.h)
│   │   ├── 01_system_storage.ino           # Hardware Watchdog (WDT) & penyimpanan NVS
│   │   ├── 02_wifi_time.ino                # WiFiManager Captive Portal, tombol reset & NTP
│   │   ├── 03_sensors.ino                  # 4x DS18B20, DHT22, Gas MQ, Ultrasonik & THI
│   │   ├── 04_automation.ino               # Logika otomatis ayam petelur & safety interlocks
│   │   ├── 05_relays_uart.ino              # Eksekutor relay (Dual-MCU UART2 / Single-ESP32)
│   │   ├── 06_telemetry_api.ino            # HTTPS Telemetry & Remote Config ke banuamanu.id
│   │   └── 07_cli_diagnostics.ino          # Diagnostik Serial Monitor & perintah CLI
│   └── Arduino_RelayController/
│       └── Arduino_RelayController.ino     # Safety Controller 4-Relay (Mega 2560 & Uno)
├── 3dDesign/
│   └── Kandang_Ayam_IoT_KiCad/             # Proyek Skema KiCad 7+ & BOM v1.0
├── docs/                                   # 📚 DOKUMENTASI LENGKAP
│   ├── 01_ANALISIS_DAN_RENCANA_MATANG.md   # Analisis sistem, benchmark ilmiah, peta pin & roadmap
│   ├── 02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md # Wiring, kalibrasi, end-user guide & troubleshooting
│   ├── 03_SPESIFIKASI_API_BANUAMANU.md     # Kontrak JSON REST API, skema DB & alert rules
│   ├── 04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md  # Panduan Git, GitHub Settings, CI/CD & rilis
│   └── BOM_v2_Lengkap.csv                  # Bill of Materials lengkap v2.0 + estimasi biaya
├── Esp32_1/                                # 🗂️ Arsip prototipe awal v1.0 (legacy)
├── ArduinoUno/                             # 🗂️ Arsip prototipe awal v1.0 (legacy)
├── Dokumentasi Teknis Pengembangan Proyek IoT Kandang Ayam (ESP32 & Arduino).pdf
├── README.md                               # Halaman utama repositori ini
├── CHANGELOG.md                            # Riwayat perubahan versi proyek
├── CONTRIBUTING.md                         # Panduan kontribusi, Git workflow & standar kode
├── SECURITY.md                             # Kebijakan keamanan IoT & keselamatan listrik AC 220V
├── CODE_OF_CONDUCT.md                      # Kode etik kontributor
├── LICENSE                                 # Lisensi MIT
├── .gitignore                              # Aturan ignore Arduino, KiCad, OS & kredensial rahasia
├── .gitattributes                          # Normalisasi line ending LF/CRLF & biner
└── .editorconfig                           # Standar format lintas editor
```

---

## 📌 Ringkasan Peta Pin Final (v2.0)

| Fungsi | ESP32 Dev Module | Arduino Mega 2560 | Arduino Uno | Proteksi Wajib |
|---|---|---|---|---|
| **4x DS18B20 Waterproof** | `D4`, `D18`, `D19`, `D21` | — | — | Pull-up `4.7 kΩ` dicabang ke `+3.3V` |
| **DHT22 (Modul PCB V182)** | `D33` | — | — | `#define DHT_SENSOR_TYPE DHT22` (urutan `+`, `out`, `-`) |
| **Sensor Gas MQ-135/137 (AO)** | `D32` (`ADC1`) | — | — | **Voltage Divider `1kΩ / 2kΩ`** |
| **Ultrasonik TRIG / ECHO** | `D25` / `D26` | — | — | **Voltage Divider `1kΩ / 2kΩ`** di `ECHO` (jika 5V) |
| **Float Switch / Reset Wi-Fi** | `D27` / `D14` | — | — | `INPUT_PULLUP` ke `GND` |
| **UART ESP32 ↔ Arduino** | `D16 (RX2)` / `D17 (TX2)` | `18 (TX1)` / `19 (RX1)` | `11 (TX)` / `10 (RX)` | **Voltage Divider `1kΩ / 2kΩ`** pada `TX Arduino → D16` |
| **Relay 1–4 (`R1–R4`)** | *(via UART / opsional)* | `Pin 22, 23, 24, 25` | `Pin 7, 6, 5, 4` | **Flyback `1N5408`** (Pompa DC) & **RC Snubber** (AC 220V) |

> ⚠️ **Catatan Kritis Hardware:** Jangan menyalakan daya AC 220V sebelum menyelesaikan **Checklist Pra-Penyalaan** di [`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md) dan membaca [`SECURITY.md`](SECURITY.md).

---

## 🚀 Mulai Cepat (*Quick Start*)

### 1. Clone Repositori & Siapkan Kredensial Lokal
```bash
git clone https://github.com/Qhiran11/KandangAyam.git
cd KandangAyam

# Salin template rahasia lokal (file secrets.h otomatis diabaikan Git!)
cp firmware_v2/ESP32_MainController/secrets.h.example firmware_v2/ESP32_MainController/secrets.h
```
Edit `firmware_v2/ESP32_MainController/secrets.h` dengan `DEVICE_ID` dan `DEVICE_API_KEY` dari akun Anda di `https://www.banuamanu.id/`.

### 2. Instal Library di Arduino IDE 2.x
Tambahkan Board Manager **ESP32 by Espressif Systems**, lalu instal library berikut melalui *Library Manager*:
- `OneWire` (Paul Stoffregen)
- `DallasTemperature` (Miles Burton)
- `DHT sensor library` + `Adafruit Unified Sensor` (Adafruit)
- `ArduinoJson` (Benoit Blanchon — kompatibel v6 & v7)
- `WiFiManager` (tzapu)

### 3. Upload Firmware Dual-MCU
1. **Arduino Safety Controller:** Buka [`firmware_v2/Arduino_RelayController/Arduino_RelayController.ino`](firmware_v2/Arduino_RelayController/Arduino_RelayController.ino), pilih `BOARD_ARDUINO_MEGA` atau `BOARD_ARDUINO_UNO`, lalu **Upload**.
2. **ESP32 Main Controller:** Buka [`firmware_v2/ESP32_MainController/ESP32_MainController.ino`](firmware_v2/ESP32_MainController/ESP32_MainController.ino), periksa `config.h` (zona waktu & kalibrasi tangki), lalu **Upload** ke board **ESP32 Dev Module**.
3. **Verifikasi Diagnostik:** Buka Serial Monitor (`115200 bps`, *Newline*), ketik `STATUS` untuk memeriksa seluruh sensor, atau hubungkan HP ke Wi-Fi **`BanuaManu-Coop-Setup`** untuk setup rumah tangga tanpa coding.

---

## 📚 Indeks Dokumentasi Lengkap

| Dokumen | Isi & Tujuan |
|---|---|
| [`docs/01_ANALISIS_DAN_RENCANA_MATANG.md`](docs/01_ANALISIS_DAN_RENCANA_MATANG.md) | Audit proyek v1.0, standar biologis ayam petelur (THI, fotoperiod, amonia), peta pin v2.0, logika otomatisasi, dan roadmap 6 fase. |
| [`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md) | Panduan keselamatan AC/DC, wiring, instalasi firmware, kalibrasi sensor, panduan pemilik rumah, troubleshooting, dan SOP perawatan. |
| [`docs/03_SPESIFIKASI_API_BANUAMANU.md`](docs/03_SPESIFIKASI_API_BANUAMANU.md) | Kontrak REST API `POST /api/v1/telemetry`, contoh JSON request/response, skema database SQL, desain dashboard, dan aturan alert. |
| [`docs/04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md`](docs/04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md) | Panduan lengkap inisialisasi Git, pengaturan GitHub (Branch Protection, Labels, Secrets), CI/CD GitHub Actions, dan proses rilis versi. |
| [`docs/BOM_v2_Lengkap.csv`](docs/BOM_v2_Lengkap.csv) | Daftar komponen lengkap (elektronika, proteksi, plumbing, mekanik kandang) beserta estimasi biaya. |
| [`3dDesign/Kandang_Ayam_IoT_KiCad/README_CARA_IMPOR.txt`](3dDesign/Kandang_Ayam_IoT_KiCad/README_CARA_IMPOR.txt) | Panduan membuka dan mengimpor skema rangkaian ke KiCad 7/8/9, EasyEDA Pro, atau DipTrace. |
| [Dokumentasi Teknis v1.0 (PDF)](Dokumentasi%20Teknis%20Pengembangan%20Proyek%20IoT%20Kandang%20Ayam%20%28ESP32%20%26%20Arduino%29.pdf) | Arsip dokumentasi teknis awal (v1.0) termasuk log penemuan protokol DHT11 V182. |

---

## 🗺️ Roadmap Ringkas

- [x] **v1.0 — Prototipe Awal:** Skema KiCad v1, uji parsial sensor DS18B20/DHT(V182)/MQ, komunikasi UART awal.
- [x] **v2.0 — Arsitektur Matang & Produksi Rumahan:** Firmware Dual-MCU ber-Watchdog, 4x DS18B20, JSN-SR04T + anti-dry-run, Pulse Misting + RH interlock, Fotoperiod NTP, WiFiManager, spesifikasi API `banuamanu.id`, serta konfigurasi GitHub CI/CD lengkap.
- [ ] **v2.1 — Upgrade Hardware Lapangan:** Revisi skema KiCad v2 (jalur ultrasonik, Float Switch, Flyback 1N5408), uji *burn-in* 72 jam, dan validasi produksi telur (HDP).
- [ ] **v3.0 — Produksi Komersial:** PCB kustom Single-ESP32/SHT31 PTFE/MQ-137/Mini UPS 12V + OTA Firmware Update dari `banuamanu.id`.

---

## 🤝 Kontribusi, Keamanan & Lisensi

- **Kontribusi:** Baca [`CONTRIBUTING.md`](CONTRIBUTING.md) dan [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md) sebelum mengirim Pull Request.
- **Keamanan & Keselamatan Listrik:** Baca [`SECURITY.md`](SECURITY.md) sebelum merakit panel listrik atau melaporkan kerentanan keamanan.
- **Riwayat Versi:** Lihat [`CHANGELOG.md`](CHANGELOG.md).
- **Lisensi:** Proyek ini dilisensikan di bawah [MIT License](LICENSE).
#   I o T K a n d a n g A y a m  
 