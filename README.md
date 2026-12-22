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
[Skema Rangkaian](#gambar-rangkaian--peta-pin-v21) •
[Monitoring HP](#monitoring-langsung-dari-browser-hp-tanpa-aplikasi) •
[Peta Pin](#peta-pin-final-v21) •
[Mulai Cepat](#mulai-cepat) •
[Dokumentasi](#indeks-dokumentasi) •
[Portal Riset](RISET.md)

</div>

---

**BanuaManu Smart Layer Coop (`IoTKandangAyam` v2.1)** adalah sistem otomasi dan pemantauan iklim mikro kandang ayam petelur skala pribadi/rumahan (*urban backyard smart layer coop*) yang dirancang **Offline-First**, dilengkapi **Dashboard Web Lokal langsung dari Browser HP (`http://192.168.4.1`) tanpa instal/build aplikasi**, terlindungi untuk beban listrik AC 220V/DC 12V, dan terintegrasi ke platform web **[https://www.banuamanu.id/](https://www.banuamanu.id/)**.

---

## Fitur Utama (Revisi v2.1)

| Subsistem | Implementasi Teknis v2.1 |
| :--- | :--- |
| **Iklim Mikro 4 Zona & THI** | **4x sensor DHT11** (Suhu + Kelembapan di 4 zona: Kiri, Tengah, Kanan, Atas/Luar — mendukung opsi `DHT22` per-sensor untuk modul PCB V182) + **1x DS18B20 Waterproof** (suhu air minum/zona basah) + perhitungan **THI (*Temperature-Humidity Index*)** standar ayam petelur tropis. |
| **Monitoring Browser HP (Tanpa App)** | **ESP32 Built-in Local Web Server (`WIFI_AP_STA`)** aktif 24/7. HP Android/iPhone cukup konek ke Wi-Fi **`BanuaManu-Coop-001`** lalu buka **`http://192.168.4.1`** (atau `http://banuamanu.local`) untuk monitoring *real-time* 2 detik, kontrol relay Manual/Auto, dan pengaturan Wi-Fi tanpa kabel OTG. |
| **Staged Cooling & Anti-Sauna** | Kipas Exhaust (`R2`) aktif duluan berbasis hysteresis Suhu/THI/RH/Gas, diikuti **Pulse Misting** (`R1`, 12 dtk ON / 180 dtk OFF) dengan **RH Interlock (< 75%)** untuk mencegah efek sauna & lonjakan amonia. |
| **Air Minum Anti-Banjir & Anti-Kering** | Ultrasonik waterproof **JSN-SR04T** dengan **Median Filter 7 sampel**, hysteresis 25%–85%, dukungan **Magnetic Float Switch**, deteksi *dry-run* 25 detik, dan timeout darurat 60 detik (`PUMP_FAULT`). |
| **Fotoperiod Otomatis (NTP)** | Penjadwalan lampu LED (`R4`) berbasis waktu **NTP** untuk menjaga total cahaya **14–16 jam/hari** (05:00–20:30) demi kestabilan produksi telur (*Hen-Day Production*). |
| **Pemantauan Gas Amonia / Bau** | Sensor **MQ-135 / MQ-137** pada `ADC1` (`GPIO 32`, bebas konflik Wi-Fi) dengan *16x oversampling*, *Exponential Moving Average* (EMA), dan *preheat* 60 detik. |
| **Fail-Safe Dual-MCU** | **Arduino Heartbeat Watchdog 30 detik** + **AVR WDT 4 detik** + **ESP32 Task WDT 30 detik** + *latched pump cutoff* independen + proteksi **MCB 2A**, **RC Snubber**, **Flyback 1N5408**, dan **3x Voltage Divider 1k/2k**. |
| **Siap Online ke `banuamanu.id`** | Aktivasi sinkronisasi **HTTPS Single-Roundtrip** (`POST /api/v1/telemetry` + *remote config*) langsung dari tab **Pengaturan & Wi-Fi** pada browser HP. |

---

## Gambar Rangkaian & Peta Pin (v2.1)

Seluruh diagram teknis resolusi tinggi (**PNG 300 DPI + SVG vektor**) tersedia pada folder khusus [`hardware/schematics/`](hardware/schematics/):

| Diagram | Berkas PNG | Berkas Vektor SVG | Cakupan |
| :--- | :--- | :--- | :--- |
| **1. Skema Utama Sistem v2.1** | [`01_Skema_Utama_Kandang_Ayam_v2.1.png`](hardware/schematics/01_Skema_Utama_Kandang_Ayam_v2.1.png) | [`.svg`](hardware/schematics/01_Skema_Utama_Kandang_Ayam_v2.1.svg) | Koneksi lengkap 4x DHT11, 1x DS18B20, Gas MQ, Ultrasonik, ESP32, Arduino, 4-Ch Relay & Catu Daya |
| **2. Peta Pin Fisik ESP32 30-Pin** | [`02_Peta_Pin_ESP32_Sensor_v2.1.png`](hardware/schematics/02_Peta_Pin_ESP32_Sensor_v2.1.png) | [`.svg`](hardware/schematics/02_Peta_Pin_ESP32_Sensor_v2.1.svg) | Pinout sisi kiri/kanan ESP32 DevKit V1 bebas konflik Wi-Fi & bebas *strapping boot* |
| **3. Proteksi Listrik AC/DC & Sinyal** | [`03_Rangkaian_Proteksi_Daya_Relay_v2.1.png`](hardware/schematics/03_Rangkaian_Proteksi_Daya_Relay_v2.1.png) | [`.svg`](hardware/schematics/03_Rangkaian_Proteksi_Daya_Relay_v2.1.svg) | MCB 2A, RC Snubber, Dioda Flyback `1N5408`, 3x Voltage Divider `1k/2k`, Pull-Up `4.7kΩ`, & *blind-spot* JSN-SR04T |
| **4. Alur Monitoring HP & Cloud** | [`04_Arsitektur_Monitoring_HP_dan_Web.png`](hardware/schematics/04_Arsitektur_Monitoring_HP_dan_Web.png) | [`.svg`](hardware/schematics/04_Arsitektur_Monitoring_HP_dan_Web.svg) | Penjelasan teknis USB OTG vs Wi-Fi AP Local Web Server (`192.168.4.1`) & integrasi `banuamanu.id` |

---

## Monitoring Langsung dari Browser HP (Tanpa Aplikasi)

> **Catatan Teknis USB OTG:** ESP32 Dev Module standar memakai chip jembatan serial `CP2102`/`CH340` (bukan antarmuka Ethernet USB), sehingga browser HP tidak dapat membuka alamat IP/`localhost` langsung lewat kabel USB OTG. Sebagai gantinya, firmware v2.1 menanamkan **Local Web Server pada Wi-Fi Access Point ESP32** yang bekerja di **semua HP Android & iPhone** tanpa kabel OTG dan tanpa aplikasi tambahan!

1. Nyalakan sistem kandang.
2. Sambungkan Wi-Fi HP ke **`BanuaManu-Coop-001`** (password default: **`banuamanu123`**).
3. Buka Chrome/Safari lalu ketik **`http://192.168.4.1`** (atau ketuk notifikasi *Captive Portal*).
4. Pantau 4x DHT11, 1x DS18B20, Gas MQ, Level Tangki Air, THI, kendalikan relay Manual/Auto, serta atur koneksi Wi-Fi rumah & `banuamanu.id` langsung dari layar HP.

---

## Peta Pin Final (v2.1)

| Komponen / Fungsi | ESP32 Dev Module | Arduino Mega 2560 | Arduino Uno | Proteksi Wajib |
| :--- | :---: | :---: | :---: | :--- |
| **4x DHT11 (4 Zona Kandang)** | `D33, D18, D19, D21` | — | — | VCC `3.3V`, kabel ≤ 1.5–2 m, casing berventilasi (ubah ke `DHT22` jika modul V182) |
| **1x DS18B20 Waterproof** | `D4` | — | — | 1x Resistor Pull-Up `4.7 kΩ` dicabang ke `+3.3V` (bukan diseri!) |
| **Gas MQ-135 / MQ-137 (AO)** | `D32` *(ADC1)* | — | — | **Voltage Divider `1 kΩ & 2 kΩ`** (`5V → 3.33V`) |
| **Ultrasonik JSN-SR04T / HC-SR04** | `D25` (TRIG), `D26` (ECHO) | — | — | **Voltage Divider `1 kΩ & 2 kΩ`** pada pin `ECHO` (jika 5V) |
| **Float Switch / Reset Wi-Fi** | `D27` / `D14` | — | — | `INPUT_PULLUP` ke `GND` |
| **UART2 (ESP32 ↔ Arduino)** | `D16` (RX2), `D17` (TX2) | `Pin 18` (TX1), `Pin 19` (RX1) | `Pin 11` (TX), `Pin 10` (RX) | **Voltage Divider `1 kΩ & 2 kΩ`** di jalur `TX Arduino → D16` |
| **Relay 1 (`R1`) — Pompa Mist 12V** | — | `Pin 22` | `Pin 7` | **Dioda Flyback `1N5408`** paralel terbalik (garis putih ke `+12V`) |
| **Relay 2 (`R2`) — Kipas Exhaust** | — | `Pin 23` | `Pin 6` | **MCB 2A** di Fasa + **RC Snubber** paralel `COM2–NO2` (jika AC 220V) |
| **Relay 3 (`R3`) — Pompa Air Minum 12V** | — | `Pin 24` | `Pin 5` | **Dioda Flyback `1N5408`** paralel terbalik + opsional Float Switch |
| **Relay 4 (`R4`) — Lampu Fotoperiod** | — | `Pin 25` | `Pin 4` | **MCB 2A** di Fasa + **RC Snubber** paralel `COM4–NO4` (jika AC 220V) |

---

## Struktur Repositori Standar

```text
IoTKandangAyam/
├── hardware/
│   ├── schematics/                      # 4 Diagram Rangkaian & Pinout v2.1 + subfolder v4_manual/ & v5_manual/
│   └── bom/BOM_v2.1_Lengkap.csv         # Daftar komponen & estimasi biaya v2.1
├── firmware_v2/
│   ├── ESP32_MainController/            # Sketch modular multi-tab ESP32 v2.1 (01..08 + web_ui.h)
│   └── Arduino_RelayController/         # Safety Controller Arduino Mega 2560 & Uno
├── firmware_v3/                         # Revisi ESP32 v3.0 (Pin Fix Esp32_1, 1-baris Serial, Smart AP)
├── firmware_v4/
│   ├── ESP32_MainController/            # Revisi ESP32 v4.1 (Dual-Core RTOS, 42 variabel, LED D23)
│   └── Arduino_RelaySafetyUno/          # Opsional Drop-in Safety Relay Uno (Pin 0/1 & 7/6/5/4, WDT + Heartbeat)
├── firmware_v5/
│   └── ESP32_MainController/            # [Terbaru v5.0] 48 variabel dinamis, Lampu 18:00-22:00, Tanpa Gas MQ (D32 bebas), Tabel Sensor 1-6, Tukar/Invert Relay & Auto-Return AUTO
├── docs/                                # Analisis, panduan instalasi, kontrak API & CI/CD
├── 3dDesign/Kandang_Ayam_IoT_KiCad/     # [Arsip v1.0] Skema KiCad 7+ awal
├── Esp32_1/ & ArduinoUno/               # [Arsip v1.0] Kode pengujian parsial awal
├── .github/                             # CI/CD GitHub Actions (Build Firmware + Quality Guards)
├── README.md, RISET.md, CHANGELOG.md, SECURITY.md, CONTRIBUTING.md, LICENSE
```

<details>
<summary><strong>Lihat rincian modul <code>firmware_v2/ESP32_MainController/</code> (v2.1)</strong></summary>

```text
firmware_v2/ESP32_MainController/
├── ESP32_MainController.ino   # Entry point: header, struct, global, setup() & loop()
├── config.h                   # Peta pin v2.1 (4x DHT11 + 1x DS18B20), ambang batas, & secrets loader
├── secrets.h.example          # Template kredensial lokal (salin -> secrets.h)
├── web_ui.h                   # Antarmuka Dashboard Lokal HP (HTML/CSS/JS di PROGMEM)
├── 01_system_storage.ino      # Hardware Task Watchdog (Core v2/v3) & NVS Preferences
├── 02_wifi_time.ino           # Wi-Fi Dual Mode (AP 192.168.4.1 + STA), DNS Captive, mDNS & NTP
├── 03_sensors.ino             # 4x DHT11, 1x DS18B20, Gas MQ, Ultrasonik Median & kalkulasi THI
├── 04_automation.ino          # Logika otomatis ayam petelur & safety interlocks
├── 05_relays_uart.ino         # Eksekutor relay Dual-MCU UART2 / Single-ESP32
├── 06_telemetry_api.ino       # JSON Builder & HTTPS Telemetry + Config (banuamanu.id)
├── 07_cli_diagnostics.ino     # Diagnostik Serial Monitor & perintah CLI (STATUS / JSON)
└── 08_local_web_server.ino    # HTTP Server Port 80 untuk monitoring & kontrol dari browser HP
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

### 2. Instal Board & Library di Arduino IDE 2.x (Hanya 4 Library Eksternal!)

Tambahkan Board Manager **ESP32 by Espressif Systems**, lalu instal 4 library berikut melalui *Library Manager*:
- `OneWire` (Paul Stoffregen)
- `DallasTemperature` (Miles Burton)
- `DHT sensor library` + `Adafruit Unified Sensor` (Adafruit)
- `ArduinoJson` (Benoit Blanchon — mendukung v6 & v7)

### 3. Upload Firmware & Mulai Monitoring di HP

1. **Arduino Safety Controller:** Buka [`Arduino_RelayController.ino`](firmware_v2/Arduino_RelayController/Arduino_RelayController.ino), pilih `BOARD_ARDUINO_MEGA` atau `BOARD_ARDUINO_UNO`, lalu **Upload**.
2. **ESP32 Main Controller:** Buka [`ESP32_MainController.ino`](firmware_v2/ESP32_MainController/ESP32_MainController.ino) (seluruh tab `01`–`08` + `config.h` + `web_ui.h` otomatis terbuka), sesuaikan `DHT1_TYPE..DHT4_TYPE` dan `GMT_OFFSET_SEC` di [`config.h`](firmware_v2/ESP32_MainController/config.h), lalu **Upload** ke **ESP32 Dev Module**.
3. **Buka di Browser HP:** Sambungkan Wi-Fi HP ke **`BanuaManu-Coop-001`** → buka **`http://192.168.4.1`**!

---

## Indeks Dokumentasi

| Dokumen | Cakupan Utama |
| :--- | :--- |
| **[`docs/00_PANDUAN_UTAMA_FIX_V5.md`](docs/00_PANDUAN_UTAMA_FIX_V5.md)** | **MASTER GUIDEBOOK FIX (`v5.0 RTOS` — TERBARU):** Acuan tunggal paling lengkap — **48 variabel dinamis** dengan panduan langkah demi langkah edit di HP, Lampu berbasis waktu **`18:00–22:00`** (+ sinkronisasi jam HP offline), penghapusan Gas MQ (`D32` bebas, hanya **2× Divider**), Tab independen **Tabel Sensor 1–6**, **Tukar Relay Real-Time 1-Klik & Invert Polaritas `R1–R4`**, serta **Auto-Return ke Mode AUTO** saat HP putus / AP mati. |
| [`docs/00_PANDUAN_UTAMA_FIX_V4.md`](docs/00_PANDUAN_UTAMA_FIX_V4.md) | Arsip Master Guidebook `v4.1 RTOS` (42 variabel, masih menyertakan Gas MQ pada `D32`). |
| [`RISET.md`](RISET.md) | Profil riset resmi untuk portal **Inovasi & Riset UKM Robotech Tadulako**. |
| [`hardware/schematics/`](hardware/schematics/) | 4 gambar rangkaian, pinout fisik ESP32, proteksi listrik AC/DC, & arsitektur monitoring HP (PNG + SVG). |
| [`docs/01_ANALISIS_DAN_RENCANA_MATANG.md`](docs/01_ANALISIS_DAN_RENCANA_MATANG.md) | Audit proyek, standar biologis ayam petelur (THI, fotoperiod, amonia), analisis USB OTG vs Web Lokal HP, & roadmap 6 fase. |
| [`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md) | Keselamatan AC/DC, wiring v2.1, instalasi firmware, kalibrasi sensor, panduan monitoring HP, troubleshooting, & SOP. |
| [`docs/03_SPESIFIKASI_API_BANUAMANU.md`](docs/03_SPESIFIKASI_API_BANUAMANU.md) | Kontrak REST API v2.1 `POST /api/v1/telemetry`, payload JSON, skema database SQL, dashboard, & aturan notifikasi. |
| [`docs/04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md`](docs/04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md) | Panduan Git, pengaturan GitHub (Branch Protection, Labels, Secrets), CI/CD Actions, & rilis biner otomatis. |
| [`docs/05_LAPORAN_BLACKBOX_TESTING.md`](docs/05_LAPORAN_BLACKBOX_TESTING.md) | Laporan hasil **Black-Box Testing langsung pada ESP32 (`COM6`)**: matriks 17 skenario, *defect log*, & bukti pengujian. |
| [`docs/06_ANALISIS_V4_FAILSAFE_DAN_UPGRADE.md`](docs/06_ANALISIS_V4_FAILSAFE_DAN_UPGRADE.md) | **Panduan & Analisis v4.0:** Arsitektur API `banuamanu.id`, 38 variabel dinamis tanpa hardcode, wiring Push Button (`D14`) + LED (`D23`), & Failsafe Profesional 8-Lapis. |
| [`hardware/bom/BOM_v2.1_Lengkap.csv`](hardware/bom/BOM_v2.1_Lengkap.csv) | Bill of Materials v2.1 lengkap (4x DHT11, 1x DS18B20, proteksi, plumbing, mekanik kandang) + estimasi harga. |
| [Dokumentasi Teknis v1.0 (PDF)](Dokumentasi%20Teknis%20Pengembangan%20Proyek%20IoT%20Kandang%20Ayam%20%28ESP32%20%26%20Arduino%29.pdf) | Arsip dokumentasi teknis awal v1.0 dan log penemuan protokol DHT11 V182. |

---

## Roadmap

- [x] **v1.0 — Prototipe Awal:** Skema KiCad v1, uji parsial sensor DS18B20/DHT(V182)/MQ, komunikasi UART awal.
- [x] **v2.0 — Arsitektur Produksi Rumahan:** Firmware ESP32 modular multi-tab, Arduino Safety Controller ber-Watchdog, JSN-SR04T + anti-dry-run, Pulse Misting + RH interlock, Fotoperiod NTP, spesifikasi API `banuamanu.id`, serta GitHub CI/CD.
- [x] **v2.1 — Revisi Sensor (4x DHT11 + 1x DS18B20) & Dashboard Browser HP:** Penyesuaian peta pin & firmware modular (`01`–`08` + `web_ui.h`), Web Server lokal `http://192.168.4.1` tanpa aplikasi/OTG, serta 4 gambar rangkaian HD di `hardware/schematics/`.
- [ ] **v2.2 — Upgrade Hardware Lapangan:** Revisi file KiCad v2.1, uji *burn-in* 72 jam, dan validasi produksi telur (HDP).
- [ ] **v3.0 — Produksi Komersial:** PCB kustom Single-ESP32, sensor SHT31 PTFE & MQ-137, Mini UPS 12V, dan HTTPS OTA Update.

---

## Kontribusi, Keamanan & Lisensi

- **Kontribusi:** [`CONTRIBUTING.md`](CONTRIBUTING.md) & [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md)
- **Keamanan & Keselamatan Listrik:** [`SECURITY.md`](SECURITY.md)
- **Riwayat Perubahan:** [`CHANGELOG.md`](CHANGELOG.md)
- **Lisensi:** [MIT License](LICENSE)
