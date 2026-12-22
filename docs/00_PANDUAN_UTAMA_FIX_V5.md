# Panduan Utama FIX (Master Guidebook) — BanuaManu Smart Layer Coop (`Firmware v5.0 RTOS`)

> **Status Dokumen:** **SATU-SATUNYA ACUAN FIX UTAMA (`v5.0.0-banuamanu-rtos`)** untuk perakitan hardware, peta pin FIX, proteksi kelistrikan AC/DC, panduan lengkap langkah demi langkah mengubah **48 variabel dinamis** di Browser HP, fitur **Tabel Sensor 1–6**, **Tukar Relay Real-Time & Invert Polaritas**, **Lampu Berbasis Waktu `18:00–22:00`**, **Auto-Return ke Mode AUTO**, integrasi website `https://www.banuamanu.id/`, failsafe 8-lapis, serta perawatan berkala.
>
> *(Seluruh diagram HD v5.0 tersedia di folder [`hardware/schematics/v5_manual/`](../hardware/schematics/v5_manual/). Untuk jalur UART2 & sensor, **selalu ikuti peta pin FIX pada Bagian 2 dokumen ini** — bukan skema v2.1 lama.)*

---

## Ringkasan Pembaruan Penting di `v5.0`

1. **Konfirmasi Pasti Total Variabel Dinamis = `48 Variabel` (0 Hardcode):** Terbagi rapi menjadi **39 variabel kontrol** di Tab **`Ubah Variabel`** (6 kelompok yang langsung terbuka tanpa menu tersembunyi + *Jump Bar*) dan **9 variabel jaringan/AP/API** di Tab **`Jaringan & Web`**.
2. **Lampu 100% Berbasis WAKTU (`18:00–22:00` NYALA, sisanya MATI):** Tidak lagi dipengaruhi sensor suhu. Mendukung sinkronisasi jam otomatis baik **online (NTP)** maupun **offline dari jam Browser HP** (otomatis saat membuka `http://192.168.4.1` atau lewat tombol **`Sinkron Jam HP`**).
3. **Penghapusan Total Sensor Gas MQ:** Seluruh kode, variabel, kartu UI, fault, dan rangkaian divider Gas MQ dihapus bersih. Pin **`D32` kini KOSONG AMAN** (*spare ADC1*), dan kebutuhan *Voltage Divider* `1 kΩ / 2 kΩ` berkurang dari 3 jalur menjadi **hanya 2 jalur** (`ECHO → D26` & `TX Uno → D17`).
4. **Tab Independen `Tabel Sensor` (Urutan Tetap 1–6):** Menampilkan nilai masing-masing sensor secara mandiri & berurut:
   - `1–4`: **Sensor Suhu 1, 2, 3, 4** (DHT22 pada `D33, D18, D19, D21`)
   - `5`: **Sensor Suhu 5 Waterproof** (DS18B20 pada `D4`)
   - `6`: **Sensor Jarak Ultrasonik** (`D25/D26` + Float Switch `D27`)
5. **Perbaikan Masalah "Relay A Nyala, Relay B Mati / Terbalik" + Tukar Relay Real-Time 1-Klik:**
   - **Snapshot State saat `AUTO → MANUAL`:** Ketika beralih ke mode MANUAL, posisi seluruh relay disalin terlebih dahulu dari kondisi aktual sehingga relay lain tidak mendadak berubah/mati sendiri.
   - **Tukar Relay Real-Time 1-Klik (`Tab Ringkasan`):** Tukar saluran fisik 2 fungsi (misal **Lampu ↔ Pompa Air**) seketika jika salah pasang kabel tanpa bongkar panel.
   - **Balik Logika Per-Channel (`inv_r1..inv_r4`):** Membalik polaritas sinyal (`ON ↔ OFF`) per channel jika modul relay atau terminal `NC/NO` bekerja terbalik.
   - **Pump Interlock Terbuka (`pump_interlock`) + Notifikasi Jelas + Jeda UART 40 ms:** Jika `Pump Interlock` mematikan misting saat pompa air dinyalakan, layar langsung menampilkan pesan kuning penyebabnya (dan interlock bisa diatur ON/OFF di `Tab Ubah Variabel`), sementara jeda non-blocking UART2 ditingkatkan ke `40 ms` untuk mencegah paket perintah saling bertabrakan.
6. **Auto-Return ke Mode `AUTO` Saat Keluar / Terputus dari Localhost:** Begitu HP terputus dari Hotspot ESP32 (`> 5 detik`) **atau** Hotspot Localhost dimatikan (Smart Timer 60 dtk habis / klik **`Matikan AP`** / `AP_OFF`), ESP32 otomatis mengembalikan mode ke **`AUTO`**, mereset tombol uji manual sementara, dan mengembalikan seluruh 4 relay ke kondisi otomatis/jadwal semula seketika!

---

## 1. File Firmware Aktif, Library & Sakelar Serial 1 Baris

| Komponen | File Sketch Utama | Status Upload & Keterangan |
| :--- | :--- | :--- |
| **ESP32 Main Controller (Wajib)** | [`firmware_v5/ESP32_MainController/ESP32_MainController.ino`](../firmware_v5/ESP32_MainController/ESP32_MainController.ino) (`v5.0.0-banuamanu-rtos`) | **WAJIB upload ke `ESP32 Dev Module`** (Dual-Core FreeRTOS, 48 variabel dinamis, 4-Tab Dashboard). |
| **Arduino Uno (Eksisting)** | [`ArduinoUno/ArduinoUno.ino`](../ArduinoUno/ArduinoUno.ino) | **TIDAK wajib re-upload** — 100% langsung cocok protokol `R1:1/R1:0..R4:1/R4:0` (`9600 bps`). |
| **Arduino Uno Safety (Opsional)** | [`firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino`](../firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino) | Opsional *drop-in upgrade* (pin & protokol sama persis, menambah AVR WDT `4s`, Heartbeat `30s`, & Hard Cutoff pompa `90s`). |

- **4 Library Arduino IDE 2.x:** `OneWire`, `DallasTemperature`, `DHT sensor library` (+ `Adafruit Unified Sensor`), dan `ArduinoJson` (v6/v7). *(FreeRTOS, WiFi, WebServer, DNSServer, Preferences sudah bawaan ESP32 Core.)*
- **Sakelar 1 Baris Serial Monitor ON/OFF** ([`config.h`](../firmware_v5/ESP32_MainController/config.h) baris 13):
  - **ON (Aktif):** `#define ENABLE_SERIAL_DEBUG` *(default aktif untuk pemantauan lewat laptop; otomatis jeda saat AP melayani HP).*
  - **OFF (Mati Total):** `// #define ENABLE_SERIAL_DEBUG` *(menghapus seluruh kode Serial dari kompilasi, 0 beban CPU, hemat `7.192 B` Flash).*
- **Kredensial Rahasia (Opsional):** Salin [`secrets.h.example`](../firmware_v5/ESP32_MainController/secrets.h.example) → `secrets.h`, atau langsung isi SSID Wi-Fi, URL API, Device ID, dan API Key lewat Browser HP pada **Tab `Jaringan & Web`**.

---

## 2. Peta Pin FIX 100% Akurat (`v5.0` — Tanpa Gas MQ)

Seluruh pin di bawah ini **100% mengikuti perangkat keras teruji `Esp32_1`** dengan penghapusan sensor Gas MQ (`D32` kini bebas):

| Subsistem / Komponen | Pin ESP32 | Pin Arduino Uno | Proteksi Wajib & Catatan Operasional |
| :--- | :---: | :---: | :--- |
| **Sensor Suhu 1–4 (DHT22 / V182)** | `D33, D18, D19, D21` | — | VCC `+3.3V`, kabel ≤ `1.5–2 m`. Urutan: 1 Kiri (`D33`), 2 Tengah (`D18`), 3 Kanan (`D19`), 4 Atas/Luar (`D21`). |
| **Sensor Suhu 5 Waterproof (DS18B20)** | `D4` | — | **1× Resistor Pull-Up `4.7 kΩ`** DICABANG dari `D4` ke `+3.3V` (jangan diseri!). |
| **Sensor Jarak 6 (Ultrasonik)** | `D25` (TRIG), `D26` (ECHO) | — | **Voltage Divider #1 (`1 kΩ & 2 kΩ`)** pada pin `ECHO` (jika modul 5V). |
| **Float Switch Pelampung (Opsional)** | `D27` | — | `INPUT_PULLUP` ke `GND` (`LOW` = Penuh). Aktifkan centang di `Tab Ubah Variabel → Bagian 1` jika dipasang. |
| **Push Button Smart Localhost** | **`D14`** | — | Kaki 1 → `D14`, kaki 2 → `GND` (`INPUT_PULLUP` internal). Singkat: AP ON 60 dtk; Tahan ≥5 dtk: Reset Wi-Fi. |
| **LED Status & Peringatan Sensor** | **`D23`** | — | **WAJIB Resistor seri `220–330 Ω`**: `D23 → R → (+) Anoda LED → (-) GND`. |
| **Komunikasi UART2 (`9600 bps`) FIX** | **`D17` (`RX2`), `D16` (`TX2`)** | **`Pin 1` (`TX`), `Pin 0` (`RX`)** | `D16 (TX2) → Pin 0 (RX Uno)`; `Pin 1 (TX Uno) →` **Voltage Divider #2 (`1 kΩ & 2 kΩ`)** `→ D17 (RX2)`. *(Cabut kabel Pin 0/1 saat upload Uno!)* |
| **Modul Relay 4-Ch (Active LOW)** | — | `Pin 7 (R1)`, `Pin 6 (R2)`, `Pin 5 (R3)`, `Pin 4 (R4)` | Default: `R1=Embun`, `R2=Kipas`, `R3=Pompa Air`, `R4=Lampu`. **Bisa ditukar & dibalik polaritasnya langsung di Web HP!** |
| **Pin `D32` (Eks Gas MQ — v5.0)** | **`D32` *(KOSONG AMAN)*** | — | Sensor Gas MQ dihapus di v5.0 — `D32` kini bebas dipakai untuk ekspansi `ADC1` masa depan. |
| **Pin Cadangan Aman Lainnya** | `D22`, `D13` *(Out)*; `VP/VN/D34/D35` *(In)* | — | Bebas *strapping boot*, siap untuk buzzer, layar I2C, atau sensor tambahan. |

> **Diagram Pinout & Wiring HD:** Lihat [`03_Peta_Pin_ESP32_dan_Wiring_FIX_v5.0.png`](../hardware/schematics/v5_manual/03_Peta_Pin_ESP32_dan_Wiring_FIX_v5.0.png).

---

## 3. Keselamatan Kelistrikan AC/DC & Rangkaian Pengaman

> **PERINGATAN KESELAMATAN 220V AC:** Cabut steker PLN sebelum merakit, mengukur, atau memindahkan kabel! Jalur **Netral AC (N) 220V WAJIB TERISOLASI** dan **DILARANG KERAS** dihubungkan ke **Ground DC (GND)** mikrokontroler.

1. **MCB 1P `2A` di Jalur Fasa (L):** Cek kabel fasa PLN dengan tespen, lewatkan melalui MCB `2A` sebelum menuju PSU 12V dan terminal `COM` relay beban AC 220V.
2. **Kalibrasi Buck Converter `12V → 5.00V`:** Ukur tegangan output Buck Converter dengan multimeter hingga tepat **`5.00V DC`** (maksimal `5.20V`) sebelum menyambungkan ke pin `VIN` ESP32 dan `5V` Arduino Uno.
3. **Kapasitor Penyangga Anti-Lag Wi-Fi AP:** Pasang kapasitor elektrolit **`470 µF – 1000 µF / 16V`** paralel dengan keramik **`100 nF`** sedekat mungkin dengan pin `5V/VIN` & `GND` ESP32 untuk meredam lonjakan arus `300–450 mA` saat Hotspot AP memancar.
4. **Dioda Flyback `1N5408` (Beban Pompa DC 12V):** Pasang paralel terbalik pada terminal Pompa Mist & Pompa Air Minum 12V (**garis putih/katoda ke `+12V`**, anoda ke `GND DC`) agar arus induktif balik tidak merusak relay/MCU.
5. **RC Snubber (Beban Kipas AC & Lampu AC 220V):** Pasang paralel pada kontak `COM–NO` relay beban AC 220V untuk meredam percikan api dan mencegah ESP32/Uno restart.
6. **Common Ground DC Murni & Hanya 2× Voltage Divider (`1 kΩ / 2 kΩ`):** Satukan seluruh `GND DC` (PSU 12V, Buck 5V, ESP32, Uno, Modul Relay, semua sensor). Karena sensor Gas MQ sudah dihapus, Anda hanya butuh **2 jalur Voltage Divider**:
   ```text
   [HANYA 2x Voltage Divider 5V -> 3.33V: (1) ECHO Ultrasonik -> D26, (2) TX Uno Pin 1 -> D17]
   Sinyal 5V ----[ 1 kOhm ]----+---- Pin Input ESP32 (D26 / D17)
                               |
                           [ 2 kOhm ]
                               |
                              GND DC

   [DS18B20 Waterproof pada D4 — Pull-Up Dicabang]
   Merah -> +3.3V | Hitam -> GND | Kuning ----+---- D4 ESP32
                                              |
                                         [ 4.7 kOhm ]
                                              |
                                           +3.3V ESP32

   [Push Button D14 & LED Peringatan D23]
   ESP32 D14 ---------------- [ Push Button ] ---------------- GND DC
   ESP32 D23 ---- [ 220-330 Ohm ] ---- (+) LED (-) ----------- GND DC
   ```
7. **Box Panel IP65 & Spacer Nilon:** Pasang PCB relay 220V di atas spacer plastik/nilon dalam box panel kedap percikan air.

> **Diagram Kelistrikan HD:** Lihat [`04_Skema_Proteksi_Listrik_AC_DC_dan_Sensor_v5.0.png`](../hardware/schematics/v5_manual/04_Skema_Proteksi_Listrik_AC_DC_dan_Sensor_v5.0.png).

---

## 4. Pengoperasian Smart Localhost HP, Jam Offline, Auto-Return & LED `D23`

### 4.1 Arsitektur Dual-Core FreeRTOS Anti-Lag (`v5.0`)
- **CORE 0 (Jaringan):** Menjalankan driver Wi-Fi, **`LocalWebTask`** (HTTP Port 80 + DNS Captive Portal + Smart Timer + Monitor Putus Klien HP), dan **`CloudSyncTask`** (HTTPS `banuamanu.id` yang otomatis jeda saat AP aktif melayani HP).
- **CORE 1 (Real-Time Kandang):** Menjalankan pembacaan sensor bergiliran tanpa `delay()` (1 DHT setiap `600 ms`, DS18B20 tiap `3 dtk`, 1 ping ultrasonik setiap `65 ms`), otomatisasi iklim & lampu tiap `500 ms`, antrean UART2 non-blocking **`40 ms`**, tombol `D14`, LED `D23`, dan CLI.

### 4.2 Cara Membuka Localhost HP, Sinkron Jam & Auto-Return ke `AUTO`
1. **Saat Boot Normal:** Hotspot AP **MATI** (`0` beban RF).
2. **Nyalakan Hotspot:** Tekan singkat **Push Button `D14`** (`0.05–4.5 dtk`). LED `D23` menyala **SOLID** dan Hotspot **`BanuaManu-Coop-001`** aktif (password default: **`banuamanu123`**).
3. **Buka Dashboard di Browser HP:** Sambungkan Wi-Fi HP ke `BanuaManu-Coop-001` → buka Chrome/Safari ke **`http://192.168.4.1`**.
4. **Sinkronisasi Jam Kandang Otomatis (Untuk Lampu `18:00–22:00`):**
   - Begitu halaman terbuka di HP, browser **otomatis mengirimkan jam HP ke ESP32** (`POST /api/time`), sehingga label `Jam Kandang` langsung berubah dari `UNSYNC` menjadi **`HP`** (atau **`NTP`** jika Wi-Fi rumah online).
   - Anda juga bisa menekan tombol biru **`Sinkron Jam HP`** kapan saja di bilah jam bagian atas.
5. **Smart Timer 60 Detik & Auto-Return ke Mode `AUTO`:**
   - Selama Anda aktif mengetuk/menggulir/mengisi angka di HP, timer idle otomatis di-reset ke **60 detik** (batas keras 15 menit/sesi).
   - **Auto-Return Aman:** Jika Anda sempat memindahkan kontrol ke mode **`MANUAL`** untuk mengetes relay, lalu **HP Anda putus dari Wi-Fi ESP32 selama `> 5 detik`** ATAU **Localhost AP mati** (idle 60 dtk habis / klik **`Matikan AP`**), sistem **OTOMATIS mengembalikan alat ke mode `AUTO`**, menghapus status uji manual sementara, dan langsung mengembalikan seluruh 4 relay ke kondisi otomatis/jadwal semula!
6. **Reset Wi-Fi Rumah:** Tahan Push Button `D14` **≥ 5 detik** untuk menghapus SSID/Password Wi-Fi rumah dan menghidupkan Hotspot Localhost.

### 4.3 Mengenal 4 Tab pada Dashboard Web HP (`http://192.168.4.1`)
| Tab Web HP | Isi & Kegunaan Utama |
| :--- | :--- |
| **1. `Ringkasan`** | KPI Suhu Rata-rata, Kelembapan, THI, Suhu 5 Waterproof, bar Level Tangki Air, **Kontrol 4 Relay (`AUTO/MANUAL`)**, dan kartu **Tukar Relay Real-Time (1-Klik)** untuk salah pasang kabel. |
| **2. `Tabel Sensor`** | **Tabel independen berurut 1–6** (Suhu 1–4 DHT22, Suhu 5 DS18B20 Waterproof, Jarak 6 Ultrasonik + Float) lengkap dengan pilihan **Auto (3 dtk)**, **Mode Hemat**, **`Baca Sekarang`**, dan **`Tahan: Pantau Cepat`** (*click-and-hold* `1.2 dtk`). |
| **3. `Ubah Variabel`** | Seluruh **39 variabel kontrol elektronika & otomatisasi** langsung terbuka dalam 6 kartu bernomor + *Jump Bar* lompat cepat + tombol **`Simpan Semua 39 Variabel Kontrol`**. Polling latar berhenti otomatis saat Anda mengisi form. |
| **4. `Jaringan & Web`** | Seluruh **9 variabel Wi-Fi Rumah (STA), Smart AP, dan Cloud `banuamanu.id`** + tombol **`Simpan 9 Variabel Jaringan & API`** + **`Reset Semua Variabel ke Default Pabrik`**. |

### 4.4 Arti 5 Pola Indikator LED (`Pin D23`)
| Pola LED pada Pin `D23` | Status Sistem | Tindakan Pengelola |
| :--- | :--- | :--- |
| **Kedip cepat 2× saat nyala** | Self-test fisik LED normal saat boot. | Normal — tidak perlu tindakan. |
| **MATI TOTAL** | Localhost OFF & seluruh sensor sehat. | Normal — sistem bekerja otomatis. |
| **NYALA SOLID** | Localhost ON (Smart Timer aktif) & seluruh sensor sehat. | Normal — HP siap akses `http://192.168.4.1`. |
| **SOLID + kedip singkat (`800/200 ms`)** | Localhost ON, tetapi ada peringatan aktif. | Lihat banner kuning/merah di bagian atas web HP. |
| **KEDIP 1 Hz (`500/500 ms`)** | Localhost OFF + ada sensor putus / Uno No-ACK. | Tekan `D14` → buka **`Tabel Sensor`** untuk melihat sensor mana yang `ERR`. |
| **KEDIP CEPAT (`150/150 ms`)** | **FAILSAFE KRITIS:** Semua suhu mati (`ALL_TEMP_LOST`), pompa terkunci (`PUMP_FAULT`), atau panas ekstrem (`THI ≥ 78 / T ≥ 32°C`). | **SEGERA** periksa fisik kandang, kipas, dan sumber/selang air minum! |

---

## 5. Daftar Lengkap 48 Variabel Dinamis (`0 Hardcode`)

Seluruh **48 variabel** tersimpan permanen di memori flash NVS ESP32 (`banuamanu50`) dan divalidasi otomatis oleh `sanitizeConfigStruct()` agar nilai keliru tidak pernah merusak kerja alat:

| Lokasi Tab & Kelompok | Jumlah | Daftar Variabel (`JSON Key`) | Nilai Default Pabrik | Batas Validasi Aman |
| :--- | :---: | :--- | :---: | :--- |
| **Tab `Ubah Variabel` → Bag. 1**<br>Tangki Air & Pompa | **10** | `tank_full_cm`, `tank_empty_cm`, `us_min_valid_cm`, `water_low_pct`, `water_high_pct`, `pump_max_run_sec`, `pump_dryrun_sec`, `pump_max_per_hr`, `us_enabled`, `use_float_switch` | `25 / 55 / 10 cm`, `25% / 85%`, `60 / 25 dtk`, `6/jam`, `ON / OFF` | `empty > full + 5 cm`; `high ≥ low + 10%`; `dryrun ≤ max - 2` |
| **Tab `Ubah Variabel` → Bag. 2**<br>Kipas Exhaust (Hysteresis) | **6** | `fan_temp_on`, `fan_temp_off`, `fan_thi_on`, `fan_thi_off`, `fan_rh_on`, `fan_rh_off` | `28.0 / 26.5°C`, `72 / 70`, `80 / 74%` | Wajib hysteresis `OFF < ON` (selisih minimal `0.5°C / 1 THI / 2% RH`) |
| **Tab `Ubah Variabel` → Bag. 3**<br>Penyemprot Embun / Misting | **5** | `mist_temp_on`, `mist_temp_off`, `mist_max_rh`, `mist_on_sec`, `mist_cooldown_sec` | `30.0 / 28.5°C`, `75%`, `12 / 180 dtk` | `OFF ≤ ON - 0.5°C`; RH `50–90%`; semprot `3–45 dtk`; jeda `30–900 dtk` |
| **Tab `Ubah Variabel` → Bag. 4**<br>Kalibrasi & Peran Sensor Suhu | **5** | `dht_temp_offset`, `dht_hum_offset`, `dht4_inside_coop`, `ds18_in_coop_avg`, `water_temp_warn_c` | `0.0°C`, `0.0%`, `ON`, `OFF`, `27.0°C` | Offset `±5.0°C` / `±20%`; peringatan suhu air `20–38°C` |
| **Tab `Ubah Variabel` → Bag. 5**<br>Jadwal Lampu Berbasis Waktu | **4** | `light_enabled`, `light_start_min`, `light_end_min`, `gmt_offset_hr` | `ON`, **`18:00`**, **`22:00`**, **`+8 (WITA)`** | Format `HH:MM` (`00:00–23:59`, dukung lintas tengah malam); UTC `-12..+14` |
| **Tab `Ubah Variabel` → Bag. 6**<br>Relay Mapping, Invert & Interlock | **9** | `ch_mist`, `ch_fan`, `ch_water`, `ch_light`, `inv_r1`, `inv_r2`, `inv_r3`, `inv_r4`, `pump_interlock` | `1, 2, 3, 4` (`R1..R4`), semua Invert `OFF`, Interlock `ON` | Channel wajib **permutasi unik `1..4`** (anti-duplikat!) |
| **Tab `Jaringan & Web`**<br>Wi-Fi, Smart AP & Cloud API | **9** | `manual_timeout_min`, `ap_duration_sec`, `telemetry_sec`, `cloud_enabled`, `api_url`, `device_id`, `api_key`, `sta_ssid`, `sta_pass` | `30 mnt`, `60 dtk`, `20 dtk`, `OFF`, `banuamanu.id` | AP `30–600 dtk`; kirim web `10–300 dtk`; manual STA `0–240 mnt` |
| **TOTAL KESELURUHAN** | **48** | **39 Variabel Kontrol + 9 Variabel Jaringan & Web** | — | Disimpan permanen NVS (`banuamanu50`) |

---

## 6. Panduan Detail Langkah demi Langkah Mengubah Variabel Elektronika & Relay di HP

Bagian ini disusun sebagai panduan praktik langsung agar Anda tahu persis **Tab mana yang diklik, kolom mana yang diisi, dan cara memverifikasi hasilnya**:

### 6.1 Cara Mengubah Ukuran Tangki Air & Kalibrasi Sensor Ultrasonik
Gunakan langkah ini setiap kali Anda mengganti ukuran tandon/galon air minum atau mengubah ketinggian pemasangan sensor:
1. Tekan tombol fisik **`D14`** → sambungkan HP ke Wi-Fi **`BanuaManu-Coop-001`** → buka **`http://192.168.4.1`**.
2. Buka **Tab `Tabel Sensor`**, lihat baris **No. 6 (`Sensor Jarak Ultrasonik`)**.
3. Kosongkan air tangki hingga batas paling bawah yang diizinkan (titik `0%`). Tekan **`Baca Sekarang`** (atau tahan tombol **`Tahan: Pantau Cepat`**) lalu catat angka **`Jarak (cm)`** — misal terbaca **`48.0 cm`**.
4. Isi air tangki hingga batas penuh (`100%`), pastikan jarak permukaan air ke muka sensor minimal `≥ 10 cm` (atau `≥ 20 cm` untuk JSN-SR04T). Catat angka **`Jarak (cm)`** — misal terbaca **`18.0 cm`**.
5. Pindah ke **Tab `Ubah Variabel`** → ketuk tombol lompat **`1. Tangki (10)`**:
   - Isi **`Jarak Penuh / 100% (cm)`** = `18.0`
   - Isi **`Jarak Kosong / 0% (cm)`** = `48.0` *(wajib lebih besar minimal `+5 cm` dari jarak penuh)*
   - Atur batas isi otomatis, misal **`Pompa NYALA jika Level ≤ (%)`** = `25` dan **`Pompa MATI jika Level ≥ (%)`** = `85`.
   - *(Jika sensor ultrasonik belum dipasang saat tahap uji, cukup hilangkan centang **`Aktifkan Sensor Jarak Ultrasonik`** agar LED `D23` tidak berkedip peringatan.)*
6. Gulir ke bawah lalu klik tombol hijau **`Simpan Semua 39 Variabel Kontrol`** → tunggu notifikasi *toast* **`39 variabel kontrol disimpan ke NVS!`**.
7. Kembali ke **Tab `Ringkasan`** → verifikasi bar **`Tangki Air`** langsung menunjukkan **`~100%`** saat penuh.

### 6.2 Cara Mengubah Ambang Suhu Kipas, Embun (Misting) & Offset Kalibrasi
1. Buka **Tab `Ubah Variabel`**, gunakan *Jump Bar*:
   - Ketuk **`2. Kipas (6)`** untuk mengatur **`Suhu Kipas ON`** (mis. `28.0°C`) dan **`Suhu Kipas OFF`** (mis. `26.5°C`), plus batas **THI** (`72 / 70`) dan **Kelembapan RH** (`80% / 74%`). Selalu pastikan angka **`OFF` lebih kecil dari `ON`** (hysteresis) agar kipas tidak cepat nyala-mati.
   - Ketuk **`3. Embun (5)`** untuk mengatur **`Suhu Embun ON`** (`30.0°C`), **`OFF`** (`28.5°C`), **`Batas Maks RH Embun`** (`75%`, anti-sauna), **`Durasi Semprot`** (`12 dtk`), dan **`Jeda / Cooldown`** (`180 dtk`).
   - Ketuk **`4. Suhu (5)`** bila bacaan sensor DHT berbeda dari termometer acuan di tengah kandang: masukkan selisihnya di **`Offset Suhu DHT`** (`-5.0` s.d. `+5.0°C`, contoh: jika DHT terbaca `0.8°C` lebih tinggi dari termometer acuan, isi `-0.8`). Atur pula centang **`Masukkan Suhu 4 (D21) ke rata-rata`** dan **`Masukkan Suhu 5 Waterproof (D4) ke rata-rata`** *(matikan jika probe D4 dicelup ke air minum!)*.
2. Klik **`Simpan Semua 39 Variabel Kontrol`** → cek hasilnya pada **Tab `Tabel Sensor`** baris `1–5`.

### 6.3 Cara Mengubah Jadwal Lampu Berbasis Waktu (`18:00–22:00`)
1. Pastikan **Jam Kandang** di bilah atas layar HP sudah sesuai jam aktual (jika masih `UNSYNC`, klik tombol biru **`Sinkron Jam HP`**).
2. Buka **Tab `Ubah Variabel`** → ketuk **`5. Lampu (4)`**:
   - Pastikan **`Aktifkan Kontrol Lampu Otomatis Berbasis Waktu`** tercentang.
   - Pilih **`Jam Lampu NYALA`** (default **`18:00`**) dan **`Jam Lampu MATI`** (default **`22:00`**) memakai pemilih waktu HP. *(Mendukung jadwal lintas tengah malam, mis. `18:00` sampai `05:00`.)*
   - Pilih **`Zona Waktu Indonesia`** (`WIB UTC+7`, `WITA UTC+8`, atau `WIT UTC+9`).
3. Klik **`Simpan Semua 39 Variabel Kontrol`**. Di luar rentang jam tersebut, lampu dijamin **MATI** dalam mode `AUTO` tanpa dipengaruhi suhu kandang.

### 6.4 Cara Menukar Relay Real-Time Tanpa Bongkar Kabel (Salah Pasang Kabel)
Misal kabel fisik **Lampu** ternyata tertukar dengan kabel **Pompa Air**:
1. Buka **Tab `Ringkasan`**, gulir ke kartu **`Tukar Relay Real-Time (Jika Salah Pasang Kabel)`**.
2. Pada dropdown **`Fungsi Relay Pertama`**, pilih **`Lampu (18:00-22:00)`**.
3. Pada dropdown **`Ditukar dengan Fungsi Relay Kedua`**, pilih **`Pompa Air Minum`**.
4. Klik tombol biru **`Tukar Channel Relay Sekarang!`**.
5. **Hasil Instan:** ESP32 langsung menukar channel fisik (`R4 ↔ R3`), menyimpannya permanen ke NVS, dan memperbarui label `[R1..R4]` pada tombol relay tanpa perlu restart atau membongkar kabel!
   - *(Atau Anda juga bisa mengatur keempat dropdown channel sekaligus secara manual di **Tab `Ubah Variabel` → Bagian 6**.)*

> **Peringatan Keselamatan Fisik Saat Menukar Channel:** Pastikan terminal fisik relay yang ditukar tetap memiliki pengaman sesuai jenis bebannya — beban **Pompa DC 12V** wajib memiliki **Dioda Flyback `1N5408`**, sedangkan beban **Kipas/Lampu AC 220V** wajib melewati **MCB `2A` + RC Snubber**!

### 6.5 Cara Memperbaiki Kasus "Relay A Nyala, Relay B Mati / Logika Terbalik"
Pada `v5.0`, ada 3 hal yang mudah dicek langsung dari HP jika relay berperilaku berlawanan:
1. **Cek Notifikasi Kuning `Pump Interlock` di `Tab Ringkasan`:** Secara default, **`Pump Interlock`** aktif agar **Pompa Embun (`Mist`)** dan **Pompa Air Minum (`Water`)** tidak menyala bersamaan (melindungi PSU 12V dari *overload*). Jadi saat Anda menyalakan Pompa Air, Embun memang sengaja dimatikan oleh sistem — dan sekarang muncul peringatan kuning di atas tombol relay. Jika PSU Anda cukup besar dan ingin keduanya bisa menyala bersamaan, buka **`Tab Ubah Variabel` → `6. Relay (9)`** lalu hilangkan centang **`Aktifkan Pump Interlock`** → Simpan.
2. **Perbaiki Modul Relay / Kabel `NC` yang Terbalik (Invert Polaritas):** Jika saat tombol di web bertuliskan **`ON`** tetapi lampu/perangkat fisik justru **MATI** (dan saat **`OFF`** justru **NYALA**):
   - Lihat nomor channel fisik di dalam kurung `[R1]`, `[R2]`, `[R3]`, atau `[R4]` pada tombol tersebut.
   - Buka **`Tab Ubah Variabel` → `6. Relay (9)`**.
   - Centang kotak **`Balik Logika R1 (Invert)`** (atau `R2`/`R3`/`R4` sesuai channel yang terbalik).
   - Klik **`Simpan Semua 39 Variabel Kontrol`** → polaritas channel tersebut langsung terbalik seketika!
3. **Uji Mode `MANUAL` Lalu Keluar (Auto-Return `AUTO`):** Di **`Tab Ringkasan`**, klik **`Ubah ke MANUAL`** (posisi relay yang sedang aktif otomatis dipertahankan agar tidak loncat!), uji tombol satu per satu, lalu saat selesai cukup klik **`Matikan AP`** atau putuskan Wi-Fi HP — dalam `> 5 detik`, sistem otomatis kembali ke mode **`AUTO`** dan mengembalikan semua relay sesuai aturan otomatis & jam lampu!

### 6.6 Cara Menghubungkan ke Wi-Fi Rumah & Website `https://www.banuamanu.id/`
Website `banuamanu.id` berperan sebagai **Server penyedia REST API (pemilik restoran)**, sedangkan ESP32 berperan sebagai **Client HTTP POST (pelanggan)**:
1. Buka **Tab `Jaringan & Web`**.
2. Isi **`SSID Wi-Fi Rumah / Router`** dan **`Password Wi-Fi`**.
3. Centang **`Aktifkan Kirim Data HTTPS ke Website (banuamanu.id)`**.
4. Isi **`URL Endpoint API Website`** (default `https://www.banuamanu.id/api/v1/telemetry`), **`Device ID`** (mis. `BM-COOP-001`), dan **`API Key / Bearer Token`** yang diperoleh dari dashboard web `banuamanu.id`.
5. Sesuaikan bila perlu **`Interval Kirim Web`** (`20 dtk`) dan **`Smart Timer Idle AP`** (`60 dtk`), lalu klik **`Simpan 9 Variabel Jaringan & API`**.
6. ESP32 akan mengirim `POST JSON` berkala dengan header `Authorization: Bearer <API_KEY>` & `X-Device-ID` serta menerapkan remote `commands`/`config` dari balasan `HTTP 200 OK` (kontrak JSON lengkap & skema SQL lihat [`03_SPESIFIKASI_API_BANUAMANU.md`](03_SPESIFIKASI_API_BANUAMANU.md)).

---

## 7. Failsafe Profesional 8-Lapis (Safe-State Ayam Petelur)

**Safe State Bawaan:** **`Embun = OFF` | `Kipas = PAKSA ON` | `Pompa Air = OFF` | `Lampu = OFF`**

1. **Lapis 1 — Plausibility & Slew-Rate Sensor:** Menolak `-127°C / 85°C` DS18B20, menolak lonjakan glitch DHT `> 8°C/siklus`, Median-7 Ultrasonik, dan fallback otomatis suhu kandang ke DS18B20 jika keempat DHT22 rusak bersamaan.
2. **Lapis 2 — Dual-MCU Watchdog:** ESP32 Task WDT `30 dtk` (+ opsional `Arduino_RelaySafetyUno.ino`: AVR WDT `4 dtk`, Heartbeat Loss `30 dtk → Kipas ON / Pompa OFF`, Hard Cutoff Pompa `90 dtk` & Misting `45 dtk`).
3. **Lapis 3 — Safe-State & Proteksi Aktuator:** `ALL_TEMP_LOST` → Kipas PAKSA ON + Embun OFF; Anti-Chatter `10 dtk`; `Pump Interlock` terkonfigurasi; Anti-Bocor Pipa (`pump_max_per_hr`); Dry-Run `25 dtk` + Max Runtime `60 dtk` + Float Switch `D27` Override; RH Interlock Embun `< 75%`.
4. **Lapis 4 — Auto-Return ke `AUTO` pada Mode Manual:** Mode `MANUAL` otomatis kembali ke **`AUTO`** jika **HP putus dari Hotspot AP (`> 5 dtk`)**, **Localhost AP dimatikan**, atau idle `30 menit` via Wi-Fi STA — dan selama MANUAL, batas keras Pompa (`pump_max_run_sec`) & Embun (`30 dtk`) tetap aktif.
5. **Lapis 5 — Sanitasi Input NVS:** `sanitizeConfigStruct()` mengunci batas aman seluruh **48 variabel** dan menolak duplikasi channel relay `R1..R4`.
6. **Lapis 6 — Boot/Brownout Diagnostics & LED `D23`:** Mencatat `esp_reset_reason()` & counter abnormal reset di NVS serta 11-bit `FaultBits` pada 5 pola kedip LED `D23`.
7. **Lapis 7 — Offline-First & Cloud Backoff:** Kontrol lokal tetap berjalan 100% tanpa internet (termasuk jam lampu dari sinkron HP), dengan *exponential backoff* Cloud (`15s → 300s`) dan jeda otomatis Cloud saat AP melayani HP.
8. **Lapis 8 — Proteksi Elektrikal Fisik:** MCB `2A`, Dioda Flyback `1N5408`, RC Snubber, **2× Voltage Divider `1k/2k`**, dan Kapasitor `470–1000 µF`.

---

## 8. Troubleshooting Lapangan, CLI Serial & SOP Perawatan

### 8.1 Matriks Troubleshooting Cepat
| Gejala di Lapangan | Penyebab Utama | Solusi Cepat |
| :--- | :--- | :--- |
| **Relay A nyala malah Relay B mati / logika terbalik** | (1) `Pump Interlock` memutus Mist saat Pompa Air ON; (2) Salah pasang kabel channel; atau (3) Modul relay / kabel `NC` polaritasnya terbalik. | (1) Cek pesan kuning di `Tab Ringkasan` (atau atur `Pump Interlock` di Bag. 6); (2) Pakai **`Tukar Relay Real-Time`**; (3) Centang **`Balik Logika R1–R4 (Invert)`** di `Tab Ubah Variabel → Bag. 6`. |
| **Lampu tidak menyala saat jam `18:00`** | Jam ESP32 masih `UNSYNC` (belum tersinkron internet/HP setelah mati listrik) atau jadwal `light_enabled` OFF. | Tekan `D14` → buka `192.168.4.1` (jam otomatis tersinkron dari HP!) atau klik **`Sinkron Jam HP`**, lalu cek Bag. 5 (`18:00–22:00`). |
| **LED `D23` kedip 1 Hz (`500 ms`)** | Ada 1+ sensor putus / belum dipasang / Arduino Uno No-ACK. | Tekan `D14` → buka **`Tabel Sensor`** untuk lihat sensor berstatus `ERR`, atau matikan centang `us_enabled` bila ultrasonik belum dipasang. |
| **LED `D23` kedip cepat (`150 ms`)** | Failsafe Kritis (`PUMP_FAULT` / `ALL_TEMP_LOST` / panas ekstrem). | Cek air & selang pompa (klik **`Reset Fault`** setelah beres), atau periksa ventilasi & kipas kandang. |
| **HP gagal membuka `192.168.4.1`** | HP otomatis pindah ke data seluler atau mengetik `https://`. | Matikan sementara data seluler / pilih *"Tetap terhubung Wi-Fi ini"*, pastikan ketik **`http://192.168.4.1`**. |
| **DS18B20 terbaca `ERR` / `-127°C`** | Resistor `4.7 kΩ` dipasang seri atau kabel data longgar. | Cabang resistor `4.7 kΩ` dari `D4` ke `+3.3V` (lihat Bagian 3), cek sambungan kabel kuning. |
| **ESP32 restart saat pompa/kipas nyala** | Back-EMF induktif atau tegangan 5V drop saat Wi-Fi AP TX. | Pastikan Dioda `1N5408` di pompa 12V, RC Snubber di AC 220V, & Kapasitor `470–1000 µF` di `5V–GND` ESP32. |

### 8.2 Perintah CLI Serial Monitor (`115200 bps`, saat `ENABLE_SERIAL_DEBUG` ON)
Ketik salah satu perintah berikut di Serial Monitor Arduino IDE (*Newline*):
- `STATUS` — Cetak tabel sensor 1–6 berurut, jam kandang, status relay (`R1..R4` + Invert), dan heap bebas.
- `JSON` — Cetak payload JSON lengkap (termasuk seluruh 48 variabel konfigurasi).
- `AP_ON` / `AP_OFF` — Nyalakan / matikan Hotspot Localhost manual *(mematikan AP langsung mengembalikan mode ke `AUTO`!)*.
- `PAUSE` — Jeda / lanjutkan tampilan otomatis tiap 5 detik.
- `RESET_FAULT` — Buka kunci `PUMP_FAULT` & hapus peringatan reset abnormal.
- `FACTORY` — Pulihkan seluruh ambang, jadwal `18:00–22:00`, channel `R1..R4`, & invert ke default pabrik *(Wi-Fi & API Key tetap aman)*.
- `SEND_NOW` — Kirim data HTTPS ke `banuamanu.id` seketika.

### 8.3 SOP Pemeliharaan Berkala
- **Harian:** Cek pengambilan telur, kecukupan air tandon, dan lihat ringkasan/jam kandang lewat HP atau `banuamanu.id`.
- **2–3 Hari:** Bersihkan baki kotoran + ganti sekam/zeolit agar bau & amonia tetap rendah secara mekanis.
- **Mingguan:** Bersihkan filter nozzle misting, lap muka sensor ultrasonik dari debu/embun, dan bersihkan jaring kipas exhaust.
- **Bulanan:** Kuras tangki air minum, cek kekencangan baut terminal AC/DC, dan uji tombol `D14` + indikator LED `D23`.

---

## 9. Hasil Verifikasi Kompilasi Resmi (`firmware_v5` v5.0.0 RTOS)

Seluruh target berikut telah lolos kompilasi nyata menggunakan `arduino-cli` dengan **0 error & 0 warning sketch**:

| Target Firmware | Board FQBN | Mode | Status | Flash | RAM / SRAM |
| :--- | :--- | :--- | :---: | :---: | :---: |
| [`firmware_v5/ESP32_MainController`](../firmware_v5/ESP32_MainController/ESP32_MainController.ino) | `esp32:esp32:esp32` | `ENABLE_SERIAL_DEBUG` **ON** | **PASS (0 error)** | `1.059.121 B` (80%) | `50.188 B` (15%, free `277.492 B`) |
| [`firmware_v5/ESP32_MainController`](../firmware_v5/ESP32_MainController/ESP32_MainController.ino) | `esp32:esp32:esp32` | `ENABLE_SERIAL_DEBUG` **OFF** | **PASS (0 error)** | `1.051.929 B` (80%, hemat `7.192 B`) | `50.020 B` (15%, free `277.660 B`) |
| [`firmware_v4/Arduino_RelaySafetyUno`](../firmware_v4/Arduino_RelaySafetyUno/Arduino_RelaySafetyUno.ino) | `arduino:avr:uno` | Opsional Safety Uno (`Pin 0/1`) | **PASS (0 error)** | `3.478 B` (10%) | `307 B` (14%, free `1.741 B`) |

*(Sakelar `ENABLE_SERIAL_DEBUG` di [`config.h`](../firmware_v5/ESP32_MainController/config.h) dibiarkan **ON** secara default agar Anda bisa memantau Serial Monitor lebih dulu, dan otomatis jeda saat Hotspot AP melayani HP.)*
