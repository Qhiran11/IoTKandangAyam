# Changelog

Seluruh perubahan penting pada proyek **BanuaManu Smart Layer Coop (`KandangAyam`)** didokumentasikan dalam file ini.

Format mengacu pada [Keep a Changelog](https://keepachangelog.com/id-ID/1.1.0/) dan penomoran versi mengikuti [Semantic Versioning](https://semver.org/lang/id/).

---

## [Unreleased]

### Planned
- Pembaruan file KiCad `.kicad_sch` v2.1 (4x DHT11, 1x DS18B20, JSN-SR04T, Float Switch `D27`, Dioda Flyback `1N5408`, PSU 12V 5A–10A).
- Laporan hasil uji *burn-in* 72 jam & validasi lapangan ayam petelur.
- Dukungan pembaruan firmware jarak jauh (*HTTPS OTA Update*) dari `banuamanu.id`.

---

## [2.1.0] - 2026-12-17

### Added
- **Dashboard Web Monitoring Lokal HP (`web_ui.h` + `08_local_web_server.ino`):**
  - ESP32 kini berjalan pada mode **Wi-Fi Dual (`WIFI_AP_STA`)** + **DNS Captive Portal** + **mDNS (`http://banuamanu.local`)**.
  - Monitoring awal langsung dari browser HP (Chrome/Safari Android & iOS) tanpa instal/build aplikasi dan tanpa kabel OTG: sambungkan HP ke Wi-Fi `BanuaManu-Coop-001` lalu buka **`http://192.168.4.1`**.
  - Halaman responsif *auto-refresh* tiap 2 detik (4x DHT11, 1x DS18B20, Gas MQ, Level Air Minum, THI), kontrol relay AUTO/MANUAL, reset fault pompa, dan tab **Pengaturan & Wi-Fi** (konfigurasi Wi-Fi rumah, sinkronisasi `banuamanu.id`, & kalibrasi tangki).
- **Folder Khusus Gambar Rangkaian & Hardware (`hardware/schematics/` & `hardware/bom/`):**
  - `01_Skema_Utama_Kandang_Ayam_v2.1.png` (& `.svg`) — Skema blok end-to-end v2.1.
  - `02_Peta_Pin_ESP32_Sensor_v2.1.png` (& `.svg`) — Pinout fisik ESP32 Dev Module 30-Pin.
  - `03_Rangkaian_Proteksi_Daya_Relay_v2.1.png` (& `.svg`) — Proteksi AC 220V, Flyback DC `1N5408`, Buck 5V, & 3x Voltage Divider `1k/2k`.
  - `04_Arsitektur_Monitoring_HP_dan_Web.png` (& `.svg`) — Analisis teknis USB OTG vs Wi-Fi AP Local Web Server & Cloud.
  - `hardware/bom/BOM_v2.1_Lengkap.csv` — BOM terbaru sesuai konfigurasi 4x DHT11 + 1x DS18B20.
- Perintah CLI baru `JSON` pada `07_cli_diagnostics.ino` untuk memudahkan uji Serial/OTG Terminal.

### Changed
- **Revisi Konfigurasi Sensor v2.1:** Diubah dari 4x DS18B20 + 1x DHT menjadi **4x DHT11 (`D33, D18, D19, D21`) + 1x DS18B20 Waterproof (`D4`)** dengan konfigurasi tipe per-sensor (`DHT1_TYPE`–`DHT4_TYPE`) dan kalkulasi rata-rata Suhu & Kelembapan 4 zona.
- Menghapus ketergantungan library eksternal `WiFiManager` karena pengaturan Wi-Fi sudah terintegrasi penuh pada Local Web Server bawaan (kini hanya butuh 4 library eksternal).
- Memperbarui kontrak payload JSON & skema SQL pada `docs/03_SPESIFIKASI_API_BANUAMANU.md`, seluruh dokumen `docs/`, `README.md`, `RISET.md`, serta *regression guards* pada `.github/workflows/`.

---

## [2.0.0] - 2026-12-15

### Added
- **Firmware ESP32 Main Controller (`firmware_v2/ESP32_MainController/` — arsitektur modular multi-tab `.ino`):**
  - Struktur sketch terpisah rapi menjadi file utama `ESP32_MainController.ino` + 7 tab modul (`01_system_storage.ino`, `02_wifi_time.ino`, `03_sensors.ino`, `04_automation.ino`, `05_relays_uart.ino`, `06_telemetry_api.ino`, `07_cli_diagnostics.ino`).
  - Akuisisi 4x DS18B20 Waterproof non-blocking (3 zona kandang *fault-tolerant* + 1 suhu air minum/luar).
  - Perhitungan **THI (*Temperature-Humidity Index*)** khusus ayam petelur tropis.
  - Sensor gas MQ-135/MQ-137 dengan *16x oversampling*, EMA filter, dan masa *preheat* 60 detik.
  - Sensor ultrasonik JSN-SR04T / HC-SR04 dengan **Median Filter 7 sampel**, hysteresis tangki air minum, deteksi *dry-run* 25 detik, timeout pompa 60 detik, dan dukungan opsional Magnetic Float Switch (`D27`).
  - **Staged Cooling + Pulse Misting** dengan **RH Interlock (<75%)** serta *pump interlock* (R1 & R3 tidak menyala bersamaan).
  - Pengatur jadwal **Lampu Fotoperiod (`R4`)** berbasis NTP (15,5 jam cahaya/hari).
  - **WiFiManager Captive Portal** (`BanuaManu-Coop-Setup`) + mode operasi **Offline-First** dan penyimpanan NVS (`Preferences`).
  - Integrasi HTTPS **Single-Roundtrip Telemetry + Remote Config Piggyback** ke `https://www.banuamanu.id/api/v1/telemetry`.
  - Pemisahan kredensial rahasia lokal melalui `secrets.h.example` -> `secrets.h` (otomatis terdeteksi via `__has_include`).
  - Task Watchdog Timer ESP32 (kompatibel Arduino-ESP32 Core v2.x & v3.x) dan CLI Serial Monitor (`STATUS`, `RESET_FAULT`, `SEND_NOW`, `RESET_WIFI`).
- **Firmware Arduino Relay Safety Controller (`firmware_v2/Arduino_RelayController/`):**
  - Dukungan dual-board **Arduino Mega 2560** (`Serial1` Pin 18/19, Relay Pin 22–25) dan **Arduino Uno** (`SoftwareSerial` Pin 10/11, Relay Pin 7–4) yang bisa dipilih via `#define` maupun flag compiler CI.
  - Protokol atomic `SET:r1,r2,r3,r4` dengan `ACK`, `PING/PONG`, dan kompatibilitas perintah lama v1.0.
  - **AVR Hardware Watchdog 4 detik**, **Heartbeat Fail-Safe 30 detik** (paksa matikan pompa R1/R3 & nyalakan kipas R2 saat ESP32 mati), serta cutoff durasi pompa independen (R1 maks. 35 dtk, R3 maks. 75 dtk).
- **Dokumentasi Teknis Lengkap (`docs/`):**
  - `docs/01_ANALISIS_DAN_RENCANA_MATANG.md`
  - `docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`
  - `docs/03_SPESIFIKASI_API_BANUAMANU.md`
  - `docs/04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md`
  - `docs/BOM_v2_Lengkap.csv`
- **Konfigurasi GitHub & Tata Kelola Repositori:**
  - `README.md`, `CHANGELOG.md`, `CONTRIBUTING.md`, `SECURITY.md`, `CODE_OF_CONDUCT.md`, `LICENSE`.
  - `.gitignore`, `.gitattributes`, `.editorconfig`.
  - `.github/ISSUE_TEMPLATE/` (Bug Report, Hardware Issue, Feature Request, Config), `PULL_REQUEST_TEMPLATE.md`, `CODEOWNERS`, `dependabot.yml`, `labels.yml`.
  - GitHub Actions CI/CD: `firmware-ci.yml` (compile ESP32 + Arduino Uno & Mega), `repo-quality.yml` (secrets, YAML/JSON/CSV, link MD, pinout regression guards), dan `release.yml` (rilis biner otomatis).

### Fixed
- **Bug Kritis Pin UART Terbalik (dari `Esp32_1/Esp32_1.ino` v1.0):** Memperbaiki definisi `#define PIN_UART_RX2 16` dan `#define PIN_UART_TX2 17` yang sebelumnya tertukar (`17` dan `16`).
- **Ketidaksinkronan Board Arduino Uno vs Mega:** Memindahkan UART Arduino Uno dari Pin 0/1 (bentrok USB upload) ke `SoftwareSerial` Pin 10/11 serta mendukung penuh Arduino Mega 2560 `Serial1` sesuai skema KiCad.
- **Anti-Flicker Relay saat Booting:** Menulis state `RELAY_OFF` sebelum `pinMode(..., OUTPUT)` pada Arduino Relay Controller.

---

## [1.0.0] - 2026-12-14

### Added
- Dokumentasi teknis awal 19 halaman (`Dokumentasi Teknis Pengembangan Proyek IoT Kandang Ayam (ESP32 & Arduino).pdf`).
- Desain skema rangkaian awal KiCad 7 (`3dDesign/Kandang_Ayam_IoT_KiCad/`) dengan proteksi AC 220V (MCB 2A, RC Snubber, clearance 3 mm, Buck Converter 12V→5V, Voltage Divider 1k/2k).
- Prototipe kode parsial di `Esp32_1/` (pengujian UART, DS18B20 tunggal, DHT11 V182 mode DHT22, dan sensor gas) serta `ArduinoUno/ArduinoUno.ino`.
- Log troubleshooting penting: identifikasi modul DHT11 biru PCB V182 menggunakan protokol 16-bit `DHT22`.
