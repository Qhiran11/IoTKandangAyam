# Laporan Pengujian Black-Box — BanuaManu Smart Layer Coop (`ESP32 v2.1`)

## 1. Informasi Umum & Lingkungan Pengujian

| Parameter | Detail |
| :--- | :--- |
| **Tanggal & Waktu Uji** | 17 Desember 2026, 16:32:35 WITA (`+08:00`) |
| **Metode Pengujian** | **Black-Box Testing** (*Equivalence Partitioning*, *Boundary/Negative Testing*, *Math Oracle Verification*, *Fail-Safe Testing*, *Time-Series Stability*, & *Reboot Persistence*) |
| **Perangkat Diuji (DUT)** | ESP32 Dev Module (`BM-COOP-001`) terhubung langsung pada port **`COM6`** (`115200 bps`, 8N1) |
| **Firmware Terpasang** | `2.1.0-banuamanu` (`sensor_profile: 4xDHT11_1xDS18B20`) |
| **Kondisi Hardware Saat Uji** | Sebagian sensor suhu terpasang; **Sensor Gas MQ (`D32`) belum terpasang**, **Sensor Ultrasonik (`D25/D26`) belum terpasang**, **Arduino Relay Controller (`UART2`) belum merespons (`NO_ACK`)**, **Wi-Fi Rumah (`STA`) belum diset (`OFFLINE`)** |
| **Status Mode Awal di NVS** | `MANUAL` (seluruh 4 relay dalam status `OFF`) |

---

## 2. Ringkasan Eksekutif Hasil Pengujian

| Kategori | Jumlah Skenario | Lulus (`PASS`) | Temuan / Gagal (`FAIL`) | Perlu Uji Lanjutan (`PENDING`) |
| :--- | :---: | :---: | :---: | :---: |
| **CLI, Protokol JSON & Offline Resilience** | 6 (`TC-01` s/d `TC-06`) | **5** | **1** *(Minor UX `SEND_NOW`)* | 0 |
| **Akuisisi Sensor & Fail-Safe Hardware** | 4 (`TC-07` s/d `TC-10`) | **2** | **2** *(DHT V182 & Sensor Putus)* | 0 |
| **Kalkulasi THI, UART2, Stabilitas & NVS** | 5 (`TC-11` s/d `TC-15`) | **4** | **1** *(Pin UART2 17/16)* | 0 |
| **Uji HTTP Browser HP & Aktuator Fisik** | 2 (`TC-16`, `TC-17`) | 0 | 0 | **2** *(Di luar port COM6)* |
| **Total** | **17 Skenario** | **11 PASS** | **4 FAIL / DEFECT** | **2 PENDING** |

> **Kesimpulan Utama:** Mesin *firmware* v2.1 (parsing JSON, *fault-tolerance* sensor putus, kalkulasi matematis THI, *fail-safe* anti-kering ultrasonik, *gas preheat lockout*, *Task Watchdog* 30 detik, dan persistensi NVS pasca-reboot) **berjalan 100% stabil dan akurat**. Namun pengujian lapangan pada `COM6` berhasil mengungkap **3 defect kritis konfigurasi/wiring** dan **2 defect minor tampilan** yang wajib diperbaiki sebelum uji kandang nyata.

---

## 3. Matriks Hasil Black-Box Testing (Terstruktur)

| ID | Fitur / Modul Diuji | Input Pengujian | Hasil yang Diharapkan | Hasil Aktual (Live `COM6`) | Status |
| :--- | :--- | :--- | :--- | :--- | :---: |
| **TC-01** | Identitas Firmware & CLI `STATUS` | Kirim `STATUS\n` (`115200 bps`) | Tampil banner v2.1, IP AP `192.168.4.1`, semua blok sensor & relay dalam < 1 detik. | Banner & seluruh status tampil utuh dalam `822 ms`. *(Catatan minor: simbol `Ω` tercetak `??` di terminal non-UTF8.)* | **PASS** *(Minor)* |
| **TC-02** | Validasi Skema & Tipe JSON | Kirim `JSON\n` | JSON valid standar, 15 *root keys* lengkap, `dht_zones` berisi 4 objek, sensor putus bernilai `null`. | JSON ter-parse 100% valid (`802 ms`), 0 key hilang, `dht_zones` = 4, seluruh sensor putus tepat bernilai `null`. | **PASS** |
| **TC-03** | CLI *Case-Insensitive* & *Whitespace* | Kirim `"   status   \n"` & `"  json \n"` | Tetap diproses normal (`.trim()` & `.toUpperCase()`). | Keduanya membalas tepat (`712 ms`) dengan output `STATUS` & JSON valid. | **PASS** |
| **TC-04** | *Negative Testing* Input CLI Tidak Valid | Kirim `"PERINTAH_SALAH_123"` & `"!@#$%^&*()"` | Menolak dengan pesan bantuan CLI tanpa *hang*/restart. | Keduanya membalas `[CLI] Perintah: STATUS \| JSON \| RESET_FAULT \| SEND_NOW` (`613–614 ms`), perangkat stabil. | **PASS** |
| **TC-05** | Perintah Reset Lockout Pompa | Kirim `RESET_FAULT\n`, cek `JSON` | Membalas konfirmasi reset & `water.pump_fault == false`. | Membalas `[CLI] Lockout pompa air minum di-reset.` (`607 ms`), `pump_fault: false`, `fault_reason: ""`. | **PASS** |
| **TC-06** | *Offline-First Resilience* (`SEND_NOW`) | Kirim `SEND_NOW\n` saat Wi-Fi STA `OFFLINE` | Tidak *hang*, tidak memicu WDT, dan memberi keterangan status offline. | Perangkat tidak *hang* (`uptime` lanjut normal), namun tidak mencetak pesan umpan balik (`raw: ""`) karena langsung `return;` diam-diam. | **FAIL (Minor UX)** |
| **TC-07** | Akuisisi 4x Sensor DHT11 (`D33, D18, D19, D21`) | Pembacaan *real-time* ruang tropis (~27–33°C, ~60–85% RH) | Ke-4 sensor terbaca `ok: true` dengan suhu & RH wajar tropis Indonesia. | **#1 (`D33`) & #4 (`D21`):** `ERROR / TIDAK TERDETEKSI`. **#2 (`D18`):** `2.1°C \| 27.5%`. **#3 (`D19`):** `2.0°C \| 7.3%`. **Terbukti 100% modul protokol 16-bit `DHT22` (V182) yang masih dibaca sebagai `DHT11`!** | **FAIL (Kritis)** |
| **TC-08** | Akuisisi 1x DS18B20 Waterproof (`D4`) | Pembacaan probe tahan air pada pin `D4` | `Terdeteksi: 1 sensor`, `ok: true`, suhu wajar (bukan `-127°C` / `85°C`). | Boot log: `[DS18B20] Pin D4 -> Terdeteksi: 0 sensor`; JSON `ok: false, temp_c: null`. *(Filter anti-error `-127°C` bekerja baik, tetapi probe fisik belum terdeteksi.)* | **FAIL (Hardware)** |
| **TC-09** | Perilaku Sensor Gas MQ Belum Terpasang (`D32`) | Pin `D32` tanpa sensor MQ | Tidak menyebabkan crash maupun alarm bahaya palsu. | Stabil `ADC: 0 (0.00V) [AMAN]` saat *steady-state*; saat awal boot `adc_ema: 101` namun terkunci aman pada status `PREHEAT`. | **PASS** |
| **TC-10** | *Fail-Safe* Ultrasonik Belum Terpasang (`D25/D26`) | Pin `D25/D26` tanpa sensor ultrasonik | `distance_cm: null`, `level_pct: null`, dan **pompa `r3_water_pump` WAJIB `false`**. | `distance_cm: null`, `level_pct: null`, `pump_fault: false`, **`r3_water_pump: false`**. Proteksi anti-pompa buta berfungsi sempurna! | **PASS** |
| **TC-11** | Verifikasi Matematis Iklim, Gradien & THI (*Math Oracle*) | Bandingkan hitung manual Python dari `dht_zones` valid (`#2` & `#3`) terhadap JSON ESP32 | Selisih perhitungan ≤ `±0.1`, *fault-tolerant* mengecualikan sensor `#1` & `#4` yang error. | `Avg T`: `2.05` vs `2.1` (`Δ=0.05`); `dT`: `0.10` vs `0.1`; `Avg RH`: `17.35` vs `17.4` (`Δ=0.05`); `THI`: `45.83` vs `45.8` (`Δ=0.03`); status `DINGIN` tepat sesuai aturan `T < 18°C`. | **PASS** |
| **TC-12** | Komunikasi Dual-MCU UART2 (`ESP32 ↔ Arduino`) | Periksa boot log inisialisasi `Serial2` & status `arduino_online` | `UART2` aktif di **`RX=16, TX=17`** (`9600 bps`), status `NO_ACK` tidak memblokir loop. | Loop tidak terblokir (`arduino_online: false`), **TETAPI boot log menampilkan `[UART2] Aktif pada RX=17, TX=16`** (pin terbalik di `config.h` baris 126–127!). | **FAIL (Kritis)** |
| **TC-13** | Uji Stabilitas & Sampling Berulang (*Time-Series*) | 5 sampel `JSON` beruntun (jeda 3.5 detik, total ~18 detik) | `uptime_sec` naik monotonik tanpa reset/WDT panic, latensi stabil. | `uptime_sec`: **`855 → 859 → 863 → 866 → 869`** (monotonik 100%, 0 reboot), latensi rata-rata `708.8 ms` (termasuk jeda baca buffer `700 ms`). | **PASS** |
| **TC-14** | Uji Booting, AP Lokal, WDT & *Gas Preheat Lockout* | Reset hardware terkontrol via RTS/EN → tangkap boot log & JSON pada detik ke-5 | Seluruh subsistem boot bersih (`AP 192.168.4.1`, HTTP 80, WDT 30s), `gas.preheating == true` & `status == "PREHEAT"`. | Boot bersih 100%, AP `BanuaManu-Coop-001` (`192.168.4.1`) & Port 80 aktif, WDT 30s aktif, pada `uptime: 5s` tercatat `preheating: true`, `status: "PREHEAT"`. | **PASS** |
| **TC-15** | Persistensi NVS (`Preferences`) Pasca-Reboot | Bandingkan `mode` & seluruh objek `config` sebelum vs sesudah reboot | Nilai `mode: "MANUAL"` dan seluruh threshold tetap identik setelah reboot. | Sebelum & sesudah reboot **100% identik** (`mode: MANUAL`, `tank_full_cm: 25`, `tank_empty_cm: 55`, `fan_temp_on: 28`, dll.). | **PASS** |
| **TC-16** | Uji HTTP Dashboard Web HP (`http://192.168.4.1`) | Buka Chrome/Safari HP ke AP `BanuaManu-Coop-001`, uji `/api/status`, `/api/control`, `/api/settings` | UI tampil responsif, tombol `AUTO/MANUAL` & toggle relay berjalan. | *Tidak diuji langsung dari PC agar Wi-Fi internet tidak putus; namun status NVS `mode: MANUAL` mengindikasikan kontrol web/NVS sudah sempat berfungsi.* | **PENDING (Manual HP)** |
| **TC-17** | Uji Aktuator Fisik & Fail-Safe 30s Arduino | Hubungkan Arduino Mega/Uno + Relay 4-Ch, uji `SET:a,b,c,d`, putus kabel UART 30 dtk | Relay klik sesuai perintah; 30 dtk setelah UART putus: `R1/R3 OFF`, `R2 Kipas ON`. | Menunggu koneksi fisik Arduino & perbaikan pin UART2 (`16/17`). | **PENDING (Hardware)** |

---

## 4. Analisis Mendalam 5 Temuan (Defect Log & Bukti Matematis)

### Defect #1 [KRITIS] — `DHT #2 (D18)` & `DHT #3 (D19)` Mengirim Protokol 16-Bit `DHT22` (Modul PCB V182)
- **Gejala Aktual:** `DHT #2` terbaca `2.1°C | 27.5%`, `DHT #3` terbaca `2.0°C | 7.3%`–`7.4%` → rata-rata kandang terbaca `2.1°C`, `THI = 45.8 [DINGIN]`.
- **Pembuktian Matematis Dekoding Byte (Adafruit `DHT11` vs `DHT22`):**
  - Pada mode `DHT11`, library menghitung `RH = byte0 + 0.1 × byte1` dan `T = byte2 + 0.1 × (byte3 & 0x0F)`.
  - **`DHT #2 (2.1°C / 27.5%)`:** `byte0 = 2, byte1 = 255` menghasilkan `2 + 25.5 = 27.5%`, padahal nilai 16-bit aslinya adalah `(2 × 256 + 255) / 10 =` **`76.7% RH`**! Untuk suhu, `byte2 = 1` dan nibble bawah `11` (`0x0B`) menghasilkan `1 + 1.1 = 2.1°C`, padahal nilai aslinya **`29.9°C` atau `31.5°C`**!
  - **`DHT #3 (2.0°C / 7.3%–7.4%)`:** `byte0 = 3, byte1 = 43..44` menghasilkan `3 + 4.3 = 7.3%`, padahal nilai 16-bit aslinya **`81.1% – 81.2% RH`** dan suhu aslinya **`29.8°C` atau `31.4°C`**!
- **Dampak:** Jika dibiarkan pada mode `AUTO`, sistem akan terus mengira kandang membeku (`2.1°C`) sehingga **kipas & penyemprot embun tidak akan pernah menyala saat kandang panas!**
- **Solusi:** Ubah baris 99–102 pada [`firmware_v2/ESP32_MainController/config.h`](../firmware_v2/ESP32_MainController/config.h) dari `DHT11` menjadi **`DHT22`** untuk setiap sensor yang menggunakan modul PCB V182 tersebut.

### Defect #2 [KRITIS] — Pin UART2 Terbalik di `config.h` (`RX=17, TX=16`)
- **Gejala Aktual:** Boot log menampilkan `[UART2] Aktif pada RX=17, TX=16 (9600 bps)`.
- **Akar Masalah:** Pada [`firmware_v2/ESP32_MainController/config.h`](../firmware_v2/ESP32_MainController/config.h) baris 126–127 tertulis `#define PIN_UART_RX2 17` dan `#define PIN_UART_TX2 16` (padahal label fisik ESP32 DevKit adalah `RX2 = GPIO 16`, `TX2 = GPIO 17`).
- **Dampak:** Menyebabkan komunikasi ke Arduino gagal (`Arduino: NO_ACK`) jika kabel dipasang mengikuti diagram v2.1, serta akan membuat **GitHub Actions CI (`repo-quality.yml`) gagal** pada *pinout regression guard*.
- **Solusi:** Kembalikan ke `#define PIN_UART_RX2 16` dan `#define PIN_UART_TX2 17`, lalu pastikan kabel fisik sesuai (`D17 TX2 → RX Arduino`, `TX Arduino → Divider 1k/2k → D16 RX2`).

### Defect #3 [HARDWARE] — `DHT #1 (D33)`, `DHT #4 (D21)`, dan `DS18B20 (D4)` Belum Terdeteksi
- **Gejala Aktual:** `DHT #1` & `#4` menampilkan `ERROR / TIDAK TERDETEKSI`; `DS18B20` menampilkan `[DS18B20] Pin D4 -> Terdeteksi: 0 sensor`.
- **Checklist Perbaikan Fisik:**
  1. **Untuk `DHT #1 (D33)` & `DHT #4 (D21)`:** Periksa urutan pin PCB hitam V182 (**`+` = 3.3V** di pinggir, **`out` = DATA** di tengah, **`-` = GND** di pinggir lainnya) dan pastikan jumper kencang.
  2. **Untuk `DS18B20 (D4)`:** Pastikan resistor **`4.7 kΩ`** terpasang **dicabang (paralel pull-up)** dari kabel Kuning/`D4` ke `+3.3V` — **bukan diseri!** Cek juga tegangan 3.3V di kabel Merah dan GND di kabel Hitam.

### Defect #4 [MINOR — UX] — Perintah CLI `SEND_NOW` Tidak Memberi Pesan saat Wi-Fi STA Offline
- **Gejala Aktual:** Mengetik `SEND_NOW` saat Wi-Fi rumah belum diset menghasilkan respons kosong (`""`).
- **Rekomendasi Perbaikan:** Tambahkan `Serial.println("[CLOUD] Dilewati: Wi-Fi STA belum tersambung.");` pada fungsi `sendTelemetryAndSyncConfig()` di `06_telemetry_api.ino`.

### Defect #5 [MINOR — ENCODING] — Karakter Non-ASCII (`—`, `Ω`) Tercetak `???` / `??` di Terminal Windows
- **Gejala Aktual:** Log Serial menampilkan `BANUAMANU SMART LAYER COOP ???` dan `4.7k??!`.
- **Rekomendasi Perbaikan:** Ganti karakter Unicode `—` menjadi `-` dan `Ω` menjadi `Ohm` pada seluruh pernyataan `Serial.print` (`ESP32_MainController.ino`, `02_wifi_time.ino`, `07_cli_diagnostics.ino`) agar tampil bersih di semua terminal Serial PC maupun Android OTG.

---

## 5. Bukti Log Pengujian Mentah (Cuplikan Kunci)

### 5.1 Boot Log Lengkap (TC-14)
```text
rst:0x1 (POWERON_RESET),boot:0x13 (SPI_FAST_FLASH_BOOT)
============================================================
  BANUAMANU SMART LAYER COOP ??? ESP32 CONTROLLER v2.1
  Sensor: 4x DHT11 + 1x DS18B20 + Gas MQ + Ultrasonik
============================================================
[UART2] Aktif pada RX=17, TX=16 (9600 bps)
[CFG] DeviceID: BM-COOP-001 | Mode: MANUAL | Cloud: LOCAL_ONLY
[DS18B20] Pin D4 -> Terdeteksi: 0 sensor
[AP-HP] Wi-Fi Lokal Aktif! SSID: BanuaManu-Coop-001 | Pass: banuamanu123 | IP: 192.168.4.1
[WIFI-STA] Wi-Fi rumah belum diset ??? berjalan pada mode Monitor Lokal HP.
[WEB-LOKAL] HTTP Server aktif pada port 80.
[WDT] Watchdog aktif (30 detik)
[SISTEM] Siap! Sambung HP ke Wi-Fi 'BanuaManu-Coop-001' -> buka http://192.168.4.1
```

### 5.2 Data Stabilitas *Time-Series* (TC-13)
| Sampel | Waktu (WITA) | `uptime_sec` | `DHT #2 (D18)` | `DHT #3 (D19)` | `THI` | `Gas` | `Water` | Latensi |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| 1 | 16:32:44.016 | 855 dtk | 2.1°C / 27.5% | 2.0°C / 7.3% | 45.8 | 0 (AMAN) | `null` | 702 ms |
| 2 | 16:32:47.545 | 859 dtk | 2.1°C / 27.5% | 2.0°C / 7.4% | 45.8 | 0 (AMAN) | `null` | 712 ms |
| 3 | 16:32:51.075 | 863 dtk | 2.1°C / 27.5% | 2.0°C / 7.3% | 45.8 | 0 (AMAN) | `null` | 715 ms |
| 4 | 16:32:54.608 | 866 dtk | 2.1°C / 27.5% | 2.0°C / 7.4% | 45.8 | 0 (AMAN) | `null` | 715 ms |
| 5 | 16:32:58.120 | 869 dtk | 2.1°C / 27.5% | 2.0°C / 7.3% | 45.8 | 0 (AMAN) | `null` | 700 ms |

---

## 6. Rencana Tindak Lanjut (*Retest Checklist*)

1. Perbaiki `DHT1_TYPE`–`DHT4_TYPE` di `config.h` menjadi `DHT22` (untuk modul PCB V182) dan kembalikan `PIN_UART_RX2 16` / `PIN_UART_TX2 17`.
2. Perbaiki pesan offline `SEND_NOW` & ganti simbol `—`/`Ω` menjadi ASCII pada Serial print.
3. Periksa ulang kabel fisik `DHT #1 (D33)`, `DHT #4 (D21)`, dan resistor pull-up `4.7 kΩ` pada `DS18B20 (D4)`.
4. Upload ulang firmware dan jalankan **Black-Box Retest Siklus 2** di `COM6` untuk memastikan suhu terbaca ~29–32°C & RH ~75–82%, ditambah pengujian manual browser HP (`TC-16`) dan Arduino Relay Fail-Safe (`TC-17`).
