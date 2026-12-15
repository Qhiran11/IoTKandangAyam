# Analisis Menyeluruh, Benchmark Profesional & Rencana Matang Proyek Smart Coop Ayam Petelur (`BanuaManu.id`)

**Versi Dokumen:** 2.0 (Evolusi dari Dokumentasi Teknis v1.0)  
**Objek:** Kandang Ayam Petelur Skala Pribadi/Rumahan (*Modular Smart Layer Coop*)  
**Target Platform Web:** `https://www.banuamanu.id/`

---

## 1. Analisis Isi Proyek Saat Ini & Maksud Proyek

### 1.1 Inventarisasi File Eksisting di Workspace
Berdasarkan pemeriksaan seluruh file pada direktori proyek `KandangAyam`, kondisi proyek saat ini berada pada **Fase Prototipe Parsial (v1.0)**:

| File / Folder | Isi & Kondisi Saat Ini | Temuan Kritis / Gap |
|---|---|---|
| `Dokumentasi Teknis Pengembangan Proyek IoT Kandang Ayam (ESP32 & Arduino).pdf` | Dokumen 19 halaman yang merancang arsitektur dual-MCU (ESP32 + Arduino Mega/Uno), keamanan kelistrikan AC 220V (MCB 2A, RC Snubber, Buck 12V→5V), peta pin, log troubleshooting DHT11 V182, dan panduan KiCad. | Belum mencakup **sensor jarak ultrasonik**, belum mencakup **pompa pengisi air minum**, belum spesifik pada biologi **ayam petelur** (misal fotoperiod & THI tropis), serta belum memiliki arsitektur integrasi web `banuamanu.id`. |
| `3dDesign/Kandang_Ayam_IoT_KiCad/` | Skema KiCad 7 (`Kandang_Ayam_IoT.kicad_sch`), file proyek (`kicad_pro`), dan `BOM.csv`. Memiliki 28 simbol, proteksi AC yang baik (clearance 3 mm, RC snubber, MCB 2A, voltage divider 1k/2k). | Belum memiliki jalur pin & proteksi untuk **sensor ultrasonik**, belum memiliki **Flyback Diode (1N5408/1N4007)** pada beban induktif pompa DC 12V, dan kapasitas adaptor 12V 3A–5A rawan drop jika 2 pompa DC aktif bersamaan. |
| `Esp32_1/` (`Esp32_1.ino`, `SensorSuhuWaterProff.ino`, `Sensor_Suhu.ino`, `sensor_gas.ino`) | 4 file `.ino` terpisah dalam 1 folder yang sama; 3 file dikomentari penuh agar tidak bentrok saat kompilasi Arduino IDE. | **Bug kritis ditemukan pada `Esp32_1.ino` baris 2–3:** komentar menyebut `RX2 (D16)` dan `TX2 (D17)`, tetapi kode terbalik (`#define RX2_PIN 17`, `#define TX2_PIN 16`)! Selain itu, `SensorSuhuWaterProff.ino` baru membaca 1 sensor (bukan 4), belum ada Wi-Fi/HTTPS, ultrasonik, maupun logika kontrol otomatis. |
| `ArduinoUno/ArduinoUno.ino` | Program eksekutor 4-channel relay (pin 7, 6, 5, 4) menggunakan Hardware `Serial` (pin 0/1). | **Ketidaksinkronan board:** Skema KiCad memakai Arduino Mega (`Serial1` pin 18/19, relay pin 22–25), sedangkan kode memakai Arduino Uno (pin 0/1 bentrok dengan USB upload). **Tidak ada fail-safe/watchdog:** jika ESP32 hang saat pompa menyala, pompa akan menyala terus-menerus hingga banjir atau terbakar! |

### 1.2 Temuan Penting dari Log Pengujian Sebelumnya (Wajib Dipertahankan!)
Dari Bab 5.2 dokumen PDF v1.0, modul sensor suhu/kelembapan **DHT11 cangkang biru (PCB V182)** yang sudah dimiliki ternyata mengirim **protokol 16-bit milik DHT22/AM2302**. Oleh karena itu, seluruh kode v2.0 wajib mempertahankan `#define DHTTYPE DHT22` (dengan konfigurasi mudah diubah di `config.h`) dan memperhatikan urutan pin PCB V182 (`+` di pinggir, `out` di tengah, `-` di pinggir lainnya).

### 1.3 Maksud & Visi Proyek
Proyek ini bukan sekadar alat tugas akhir statis, melainkan **produk kandang ayam petelur pintar berskala pribadi/rumahan (*urban/backyard smart layer coop*)** yang:
1. **Fleksibel ditempatkan di berbagai rumah pribadi** (plug-and-play, setup Wi-Fi tanpa perlu ubah kode, tidak berisik, tidak bau ke tetangga).
2. **Menjaga iklim mikro khusus ayam petelur** agar produksi telur (*Hen-Day Production*) optimal dan kualitas cangkang tetap kuat meskipun di iklim tropis Indonesia yang panas dan lembap.
3. **Mengotomatiskan suplai air minum & pendinginan** secara aman (anti-lubér, anti-kering, anti-korsleting).
4. **Terhubung ke website `https://www.banuamanu.id/`** untuk pemantauan real-time, histori data, peringatan dini (*alert*), dan kendali jarak jauh.

---

## 2. Benchmark Proyek Profesional & Standar Ilmiah (Riset Sumber Eksternal)

Sebagai bahan pertimbangan agar proyek terstruktur setara standar industri/komersial, berikut analisis referensi profesional dari peternakan modern dan komunitas open-source:

### 2.1 Standar Biologis Ayam Petelur (Hy-Line, Hendrix Genetics, Medion Indonesia)
| Parameter Lingkungan | Rentang Ideal (Layer >18 Minggu) | Toleransi Tropis Indonesia | Dampak Jika Melenceng |
|---|---|---|---|
| **Suhu Kandang** | 18°C – 24°C | 24°C – 28°C (maks. < 29°C) | >28°C memicu *heat stress*, *panting*, nafsu makan turun, cangkang telur tipis/retak (*respiratory alkalosis*), produksi telur turun drastis. |
| **Kelembapan Relatif (RH)** | 50% – 70% | 55% – 75% | >75–80% saat panas menghalangi pendinginan alami ayam (*panting* gagal), litter basah, dan memicu gas amonia serta penyakit napas (CRD/Snot). |
| **THI (Temp-Humidity Index)** | < 70 (Nyaman) | 70–74 (Waspada), ≥75 (Bahaya) | Metrik gabungan suhu & kelembapan; jauh lebih akurat dibanding membaca suhu saja di negara tropis. |
| **Gas Amonia ($NH_3$)** | < 10 ppm | Maksimal < 20–25 ppm | Merusak silia saluran napas & kornea mata, menurunkan produksi telur, dan menimbulkan komplain bau di lingkungan perumahan. |
| **Pencahayaan (Fotoperiod)** | **14 – 16 jam/hari** (10–20 lux) | Konsisten setiap hari | **Sangat krusial!** Cahaya menstimulasi hormon FSH & LH untuk ovulasi. Durasi cahaya yang mendadak berkurang bisa memicu *molting* (berhenti bertelur). |
| **Air Minum** | 250–350 ml/ekor/hari (naik hingga 500 ml saat panas) | Suhu air ideal < 25°C | Kekurangan air 12–24 jam saja dapat menghentikan produksi telur berhari-hari; air terlalu hangat (>28°C) membuat ayam enggan minum. |

### 2.2 Perbandingan dengan Sistem Komersial & Proyek Open-Source Terstruktur

| Referensi | Arsitektur & Keunggulan Kunci | Pelajaran yang Diadopsi ke Proyek `BanuaManu` |
|---|---|---|
| **Munters Rotem (Rotem Pro/Trio) & Agrologic Temptron** *(Standar Industri Closed-House)* | Menggunakan kontrol **bertingkat (*staged cooling*)**: kipas menyala duluan (*wind-chill*), baru pendingin evaporatif/misting secara **intermiten (siklus detik ON / menit OFF)** dengan **interlock kelembapan**; dilengkapi pengatur fotoperiod, alarm kegagalan daya/sensor, dan *hardwired fail-safe*. | 1) Terapkan **Staged Cooling + Pulse Misting + RH Interlock** (jangan semprot air saat RH ≥ 75%!).<br>2) Manfaatkan Relay 4 untuk **Lampu Fotoperiod 15–16 jam**.<br>3) Tambahkan **Watchdog Fail-Safe** & alarm anomali. |
| **Closed-House Tropis Indonesia (Medion / Litbang Peternakan)** | Menekankan **Jebakan Kelembapan Tropis**: penyemprotan air bertekanan rendah membasahi kotoran & memperparah amonia; gunakan nozzle kabut halus (*fine mist*) + *nipple drinker* + ventilasi tarikan (*exhaust*). | Jangan pakai tempat minum terbuka di dalam kandang; gunakan **Nipple Drinker** dari tangki header + nozzle mist halus 0.2–0.3 mm (tekanan cukup) dengan durasi semprot singkat (10–15 detik). |
| **Open-Source Smart Coop (`Friedjof/AutomaticChickenFeeder`, `Sage-Grouse/WiFi_ESP32_Coop_Door`, `dbrgn/chicken-coop`, ESPHome)** | Struktur firmware modular (pisah `config`, sensor, aktuator, jaringan), **Captive Portal / WiFiManager** untuk konfigurasi rumah tangga, sinkronisasi waktu **NTP/RTC**, *offline-first autonomous control* (tetap jalan tanpa internet), serta protokol REST API/MQTT ringan. | 1) Wajib pakai **WiFiManager** agar kandang mudah dipasang di rumah siapa saja.<br>2) Logika kontrol wajib berjalan **otonom di edge (ESP32)** meski Wi-Fi putus.<br>3) Kirim data JSON terstruktur ke `banuamanu.id` + dukung ubah konfigurasi jarak jauh (*remote config*). |
| **Desain Urban Backyard Coop Modern** | Fokus pada **anti-bau** (alas karbon kering/zeolit/baki tarik), **anti-bising** (kipas senyap, insulasi dinding), dan **modular** (mudah dibersihkan dari luar). | Sertakan baki kotoran tarik (*slide-out tray*), taburan zeolit/sekam kering, dan kipas *low-noise* dalam paket desain mekanik kandang. |

---

## 3. Analisis Kelebihan & Kekurangan Desain Saat Ini

### 3.1 Kelebihan Desain Anda Saat Ini
1. **Keamanan Kelistrikan Sudah Sangat Baik (Di Atas Rata-Rata Proyek DIY):** Penggunaan MCB 2A pada jalur Fasa, RC Snubber pada relay AC 220V, Buck Converter terpisah (anti-brownout), dan Voltage Divider 1k/2k untuk proteksi pin 3.3V ESP32 sudah sangat tepat.
2. **Pemetaan Suhu Multi-Titik (4x DS18B20 Waterproof):** Sangat unggul! Kandang ayam sering memiliki *hot-spot* (bagian atas/belakang jauh lebih panas dari bagian depan). Dengan 4 sensor tahan air, rata-rata suhu akurat, tahan cipratan embun, dan 1 probe bisa dimanfaatkan untuk mengukur **suhu air minum** atau **suhu udara luar (ambient)**.
3. **Konsep Pemisahan Sensor & Aktuator:** Menggunakan ESP32 untuk IoT + akuisisi sensor dan Arduino sebagai eksekutor relay memberikan isolasi fisik yang baik selama dilengkapi mekanisme *watchdog*.
4. **Sudah Memiliki Skema KiCad & Log Troubleshooting Nyata:** Dokumentasi v1.0 dan penemuan bug protokol DHT11 V182 menghemat banyak waktu di lapangan.
5. **Visi Produk Sangat Kuat:** Pasar kandang ayam petelur rumahan (*urban egg farming*) punya daya tarik tinggi untuk ketahanan pangan keluarga dan edukasi, apalagi dengan integrasi web mandiri (`banuamanu.id`).

### 3.2 Kekurangan, Risiko Teknis & Solusi Perbaikannya

| Aspek | Kekurangan / Risiko Saat Ini | Dampak di Lapangan | Solusi Matang (v2.0) |
|---|---|---|---|
| **Sensor Jarak Ultrasonik** | Jika memakai **HC-SR04 biasa** di atas tangki air, uap/kondensasi akan cepat merusak transduser & pembacaan melompat-lompat (*spike*). Pin `ECHO` 5V juga merusak ESP32 jika tanpa pembagi tegangan. | Pompa air minum gagal mengisi (ayam dehidrasi) atau menyala terus hingga kandang banjir! | 1) **Wajib upgrade ke JSN-SR04T (waterproof)** + pasang ≥25 cm di atas permukaan air maks (hindari *blind spot* 20 cm). Jika sementara pakai HC-SR04, WAJIB tambah Voltage Divider 1k/2k di pin ECHO.<br>2) Terapkan **Median Filter (7 sampel)** + **Hysteresis** + **Timeout Pompa Maks. 60 detik**.<br>3) Pasang **Float Switch (sakelar pelampung magnet)** seri/paralel sebagai **pengaman anti-lubér hardware**! |
| **Sensor Suhu & Kelembapan (DHT11/V182)** | DHT11/DHT22 rawan *drift* & jenuh di lingkungan lembap/berdebu kandang ayam; kabel >1.5 meter pada 3.3V rawan error `NaN`. | Kontrol kelembapan/THI tidak akurat jika sensor rusak. | Untuk prototipe saat ini, tetap pakai modul V182 (mode `DHT22`) dalam **pelindung jaring halus (*breathable shield*)** jauh dari semprotan langsung. Untuk **versi produksi/komersial**, sangat disarankan upgrade ke **SHT30 / SHT31 dengan filter PTFE anti-debu** (ada *internal heater* anti-kondensasi). |
| **Sensor Gas (MQ-135 / MQ-2)** | MQ-135 bukan sensor amonia murni (terpengaruh CO2, bau pakan, kelembapan, suhu) & butuh *preheating* + kalibrasi ulang rutin. | Nilai "ppm" tidak akurat secara ilmiah dan rawan *false alarm* saat cuaca lembap. | 1) Tampilkan di web sebagai **Indeks Kualitas Udara / Amonia (AQI/Level: Aman–Waspada–Bahaya)** + estimasi ppm relatif (bukan klaim alat lab), dengan **periode preheat 60 detik** & *moving average*.<br>2) Untuk versi lanjut, upgrade ke **MQ-137** (spesifik $NH_3$) atau sensor elektrokimia **ZE03-NH3**. |
| **Logika Penyemprot Embun (Misting)** | Belum ada interlock kelembapan & siklus pulsa. Di iklim tropis lembap, menyemprot terus-menerus membasahi ayam & kotoran. | Efek sauna (*heat stress* memburuk), bulu basah, amonia melonjak, tetangga terganggu bau. | Terapkan **Pulse Misting** (misal 12 detik ON, 180 detik OFF) yang **HANYA aktif jika Suhu ≥ 30°C DAN RH < 75%**. Jika RH ≥ 75%, misting diblokir dan hanya kipas yang menyala. |
| **Ketiadaan Fotoperiod** | Ayam petelur butuh 14–16 jam cahaya/hari; proyek sebelumnya menaruh "lampu pemanas" di Relay 3 (lebih cocok untuk anak ayam/broiler, bukan ayam petelur dewasa). | Produksi telur tidak stabil / turun drastis saat musim mendung atau hari pendek. | Pindahkan **Pompa Air Minum ke Relay 3**, dan gunakan **Relay 4 untuk Lampu LED Fotoperiod** (jadwal otomatis via NTP/RTC agar total cahaya konsisten 15–16 jam/hari). |
| **Arsitektur Dual-MCU & Proteksi DC** | 1) Bug pin RX2/TX2 terbalik di `Esp32_1.ino`.<br>2) `ArduinoUno.ino` belum punya *watchdog fail-safe*.<br>3) Belum ada **Flyback Diode** di pompa 12V DC.<br>4) PSU 12V 3A terlalu mepet untuk 2 pompa DC. | ESP32 reset saat pompa DC mati (EMI *back-EMF*), brownout saat 2 pompa nyala bareng, atau banjir jika ESP32 crash. | 1) Perbaiki pin UART (`RX2=16, TX2=17`) & pakai protokol perintah ber-ACK + **Heartbeat Watchdog 30 detik** di Arduino.<br>2) Pasang **Dioda Flyback 1N5408** paralel terbalik di tiap pompa 12V DC.<br>3) Gunakan **PSU 12V 5A–10A** + *software pump interlock* (pompa mist & pompa minum tidak menyala di detik yang sama).<br>4) Catatan v3 (produksi massal): pertimbangkan **Single ESP32** agar biaya BOM & titik kegagalan jauh lebih rendah. |
| **Kesiapan Produk Rumahan** | Kredensial Wi-Fi masih hardcoded; belum ada *local fallback* jika internet putus; belum ada proteksi mati listrik PLN. | Pembeli rumahan tidak bisa ganti Wi-Fi; ayam berisiko mati kepanasan saat mati lampu siang hari. | Gunakan **WiFiManager (Captive Portal)**, kontrol **Offline-First**, ventilasi pasif aman, dan opsi **Mini UPS 12V**. |

---

## 4. Rencana Matang & Arsitektur Sistem v2.0

### 4.1 Diagram Arsitektur End-to-End

```mermaid
flowchart LR
    subgraph SENSORS["Layer 1: Akuisisi Sensor Kandang"]
        DS1["4x DS18B20 Waterproof<br/>(3 Zona Kandang + 1 Suhu Air/Luar)"]
        DHT["DHT22 / Modul V182<br/>(Suhu & Kelembapan Udara)"]
        GAS["Sensor Gas MQ-135 / MQ-137<br/>(Indeks Amonia/Bau)"]
        US["Ultrasonik JSN-SR04T / HC-SR04<br/>+ Float Switch Pengaman"]
    end

    subgraph EDGE["Layer 2: Edge Controller (Offline-First)"]
        ESP["ESP32 Dev Module<br/>- WiFiManager + NTP Clock<br/>- Filter Median & Moving Avg<br/>- Kalkulasi THI & Logika Otomatis<br/>- HTTPS Client ke banuamanu.id"]
        ARD["Arduino Mega 2560 / Uno<br/>- Eksekutor Relay 4-Ch<br/>- Watchdog Hardware (WDT)<br/>- Heartbeat Timeout 30s<br/>- Max Pump Runtime Cutoff"]
    end

    subgraph ACT["Layer 3: Aktuator & Proteksi Listrik"]
        R1["Relay 1: Pompa Mist 12V DC<br/>(+ Dioda Flyback 1N5408)"]
        R2["Relay 2: Kipas Exhaust 220V/12V<br/>(+ RC Snubber jika AC)"]
        R3["Relay 3: Pompa Air Minum 12V DC<br/>(+ Dioda Flyback + Float Switch)"]
        R4["Relay 4: Lampu Fotoperiod LED<br/>(+ RC Snubber jika AC)"]
    end

    subgraph CLOUD["Layer 4: Platform Web banuamanu.id"]
        API["REST API HTTPS<br/>/api/v1/telemetry & /config"]
        DB["Database Time-Series<br/>& Alert Engine (WA/Telegram)"]
        WEB["Dashboard Web Pemilik<br/>Monitoring, Grafik, Mode Auto/Manual"]
    end

    DS1 & DHT & GAS & US --> ESP
    ESP <-->|"UART 9600 bps<br/>(Command + ACK + Heartbeat)"| ARD
    ARD --> R1 & R2 & R3 & R4
    ESP <-->|"Wi-Fi HTTPS JSON<br/>(Interval 15-30 dtk)"| API
    API <--> DB <--> WEB
```

### 4.2 Strategi Penempatan 4x Sensor Suhu Waterproof DS18B20
Agar 4 sensor memberikan data diagnostik yang bermakna:
1. **`T1` (Pin D4) — Zona Kiri / Sisi Inlet Udara:** Mengukur suhu udara masuk.
2. **`T2` (Pin D18) — Zona Tengah (Level Kepala Ayam):** Acuan utama kenyamanan termal ayam petelur.
3. **`T3` (Pin D19) — Zona Kanan / Sisi Exhaust (atau Rak Atas):** Mendeteksi akumulasi panas (*hot-spot*) dan gradien suhu (`deltaT = max - min`).
4. **`T4` (Pin D21) — Suhu Air Minum (dicelup di tangki header) *atau* Suhu Udara Luar Kandang:** Memastikan air minum tetap sejuk (<25°C) atau membandingkan efektivitas pendinginan kandang terhadap suhu luar.
   - *Catatan Firmware:* Rata-rata suhu kandang (`tempCoopAvg`) otomatis dihitung dari `T1, T2, T3` (dan otomatis mengecualikan sensor mana pun yang sedang rusak/`-127°C` sehingga sistem tetap *fault-tolerant*!).

### 4.3 Peta Pin Final v2.0 (ESP32 + Arduino)

#### A. Peta Pin ESP32 Dev Module (30-Pin)
| Komponen | Pin ESP32 | Tegangan VCC | Rangkaian Pengaman Wajib | Keterangan |
|---|---|---|---|---|
| **DS18B20 #1 (Zona Kiri)** | `GPIO 4` (D4) | `+3.3V` | Pull-up `4.7 kΩ` ke `+3.3V` | Bus 1-Wire independen |
| **DS18B20 #2 (Zona Tengah)** | `GPIO 18` (D18) | `+3.3V` | Pull-up `4.7 kΩ` ke `+3.3V` | Bus 1-Wire independen |
| **DS18B20 #3 (Zona Kanan)** | `GPIO 19` (D19) | `+3.3V` | Pull-up `4.7 kΩ` ke `+3.3V` | Bus 1-Wire independen |
| **DS18B20 #4 (Air Minum / Luar)** | `GPIO 21` (D21) | `+3.3V` | Pull-up `4.7 kΩ` ke `+3.3V` | Bus 1-Wire independen |
| **DHT22 (Modul V182)** | `GPIO 33` (D33) | `+3.3V` | `INPUT_PULLUP` (kabel <1.5m) | Urutan PCB V182: `+`, `out`, `-` |
| **Gas MQ-135 / MQ-137 (AO)** | `GPIO 32` (D32) | `+5V` (Buck) | **Voltage Divider `1kΩ & 2kΩ`** | ADC1_CH4 (aman saat Wi-Fi ON) |
| **Ultrasonik TRIG** | `GPIO 25` (D25) | `+5V` (Buck) | Langsung (Output 3.3V terbaca HIGH) | Digital output aman dengan Wi-Fi |
| **Ultrasonik ECHO** | `GPIO 26` (D26) | — | **Voltage Divider `1kΩ & 2kΩ`** (wajib jika 5V/HC-SR04!) | Digital input aman dengan Wi-Fi |
| **Float Switch Overflow (Opsional)** | `GPIO 27` (D27) | — | `INPUT_PULLUP` ke GND (Switch NC/NO) | Pengaman hardware anti-banjir tangki air |
| **Tombol Reset Wi-Fi (Opsional)** | `GPIO 14` (D14) | — | `INPUT_PULLUP` ke GND (tahan 5 dtk) | Memicu ulang portal WiFiManager |
| **UART RX2 (dari TX Arduino)** | `GPIO 16` (RX2) | — | **Voltage Divider `1kΩ & 2kΩ`** (5V → 3.3V) | *Diperbaiki! Sebelumnya terbalik di `Esp32_1.ino`* |
| **UART TX2 (ke RX Arduino)** | `GPIO 17` (TX2) | — | Langsung | Kirim 3.3V ke RX 5V Arduino |

#### B. Peta Pin Arduino Eksekutor Relay (Mendukung Mega 2560 & Uno)
| Fungsi | Pin Arduino Mega 2560 *(Rekomendasi KiCad)* | Pin Arduino Uno *(Opsi SoftwareSerial)* | Beban & Proteksi Wajib |
|---|---|---|---|
| **UART RX (dari ESP32 D17)** | `Pin 19` (`RX1`) | `Pin 10` (`SW_RX`) | Langsung (USB Pin 0/1 tetap bebas!) |
| **UART TX (ke ESP32 D16)** | `Pin 18` (`TX1`) | `Pin 11` (`SW_TX`) | Lewat Voltage Divider `1kΩ & 2kΩ` |
| **Relay 1 (`R1`)** | `Pin 22` | `Pin 7` | **Pompa Penyemprot/Embun 12V DC** + **Dioda Flyback 1N5408** |
| **Relay 2 (`R2`)** | `Pin 23` | `Pin 6` | **Kipas Angin / Exhaust Fan** + **RC Snubber** (jika AC 220V) / Flyback (jika DC) |
| **Relay 3 (`R3`)** | `Pin 24` | `Pin 5` | **Pompa Isi Air Minum 12V DC** + **Dioda Flyback 1N5408** |
| **Relay 4 (`R4`)** | `Pin 25` | `Pin 4` | **Lampu LED Fotoperiod (14–16 jam)** + **RC Snubber** (jika AC 220V) |

### 4.4 Aturan Logika Otomatisasi Profesional (Hysteresis & Safety)
1. **Perhitungan THI (Temperature-Humidity Index untuk Unggas):**
   $$\text{THI} = (1.8 \times T + 32) - (0.55 - 0.0055 \times RH) \times (1.8 \times T - 26)$$
   - `THI < 72`: Aman / Nyaman
   - `72 <= THI < 76`: Waspada (Kipas ON)
   - `THI >= 76`: Bahaya Heat Stress (Kipas ON + Pulse Misting jika RH mengizinkan + Alert Web)
2. **Kontrol Kipas Exhaust (`R2` — Prioritas Utama):**
   - **NYALA** jika salah satu terpenuhi: `Suhu Rata-rata ≥ 28.0°C` **ATAU** `THI ≥ 72.0` **ATAU** `Gas ADC ≥ 1500` (Waspada/Bahaya) **ATAU** `RH ≥ 80%` (buang lembap berlebih).
   - **MATI** jika SEMUA kembali aman (hysteresis): `Suhu ≤ 26.5°C` **DAN** `THI ≤ 70.0` **DAN** `Gas ADC ≤ 1200` **DAN** `RH ≤ 74%`.
3. **Kontrol Penyemprot Embun (`R1` — Pulse Misting + RH Interlock):**
   - **Syarat Aktif:** `Suhu ≥ 30.0°C` **DAN** `RH < 75.0%` **DAN** Pompa Air Minum sedang OFF (*pump interlock*).
   - **Pola Siklus:** Semprot selama **12 detik ON**, lalu jeda penguapan **180 detik (3 menit) OFF**.
   - **Blokir Otomatis:** Langsung MATI jika `RH ≥ 76%` atau `Suhu ≤ 28.5°C`.
4. **Kontrol Pompa Air Minum (`R3` — Ultrasonik Median + Hysteresis + Anti-Kering):**
   - **Pembacaan:** Ambil 7 sampel ultrasonik, buang outlier, ambil nilai **median** → konversi ke `persentase air (0–100%)`.
   - **NYALA** jika `Air ≤ 25%` (dan Float Switch tidak mendeteksi penuh, serta tidak dalam status *lockout fault*).
   - **MATI** jika `Air ≥ 85%` **ATAU** Float Switch aktif penuh **ATAU** durasi menyala melebihi batas aman **`MAX_REFILL_SECONDS` (60 detik)**.
   - Jika timeout 60 detik tercapai namun air belum naik → masuk status **`PUMP_FAULT`** (pompa dikunci OFF agar tidak terbakar/banjir, kirim notifikasi darurat ke `banuamanu.id`, bisa di-reset dari web atau tombol reset!).
5. **Kontrol Lampu Fotoperiod (`R4` — Berbasis Jam NTP):**
   - Ayam petelur butuh terang **05:00 – 20:30 WIB** (~15.5 jam). Karena siang hari (06:30–17:30) umumnya sudah ada cahaya matahari, lampu suplemen otomatis menyala pada **05:00 – 06:30** dan **17:30 – 20:30** (jadwal dapat diubah dari dashboard `banuamanu.id`!).
6. **Fail-Safe Komunikasi Dual-MCU (Heartbeat Watchdog):**
   - ESP32 mengirim `PING` atau perintah status ke Arduino setiap 5 detik.
   - Jika Arduino tidak menerima paket valid dari ESP32 selama **30 detik**:
     - `R1` (Pompa Mist) dan `R3` (Pompa Air Minum) **WAJIB MATI OTOMATIS** (mencegah banjir & pompa terbakar).
     - `R2` (Kipas) dibiarkan **ON** (aman untuk mencegah ayam mati kepanasan saat kontroler error).
     - Arduino juga mengaktifkan **Hardware Watchdog (`WDT 4 detik`)** agar tidak pernah hang permanen.

---

## 5. Komponen Pendukung Proyek (Di Luar Elektronika Inti)

Agar kandang benar-benar berhasil digunakan di rumah-rumah pribadi, perhatikan 4 kelompok komponen pendukung berikut:

### 5.1 Komponen Tambahan Elektronika & Proteksi (Upgrade dari BOM v1.0)
- **Sensor Ultrasonik Waterproof `JSN-SR04T` (v3.0)** (pengganti HC-SR04 biasa).
- **Magnetic Float Switch (Sakelar Pelampung PP/Stainless)** — pengaman anti-banjir tangki minum.
- **2x Dioda Flyback `1N5408` (3A) atau `1N4007`** — wajib dipasang paralel terbalik pada terminal Pompa Mist 12V & Pompa Air Minum 12V.
- **Upgrade Adaptor/PSU 12V DC menjadi `12V 5A – 10A` (disarankan merk MeanWell LRS-100-12 / adaptor 12V 6A berkualitas)** untuk menangani arus start (*inrush*) pompa DC.
- **2x Resistor `1kΩ` + 2x Resistor `2kΩ` tambahan** (untuk Voltage Divider pin `ECHO` ultrasonik jika 5V).
- **Box Panel Waterproof IP65 (misal Duradus/Box Panel PVC 20x30x12 cm)** + **Cable Gland PG7/PG9/PG11** agar kelembapan & debu kandang tidak masuk ke PCB.
- **ELCB / RCCB 30mA (opsional sangat disarankan untuk versi komersial rumahan)** untuk melindungi pemilik rumah dari sengatan listrik di area basah.
- **Opsi Cadangan Listrik (Mini UPS):** Baterai LiFePO4 12V 6Ah–12Ah + modul charger/ATS otomatis (sangat penting jika kandang semi-tertutup agar kipas DC tetap berputar saat PLN padam).

### 5.2 Komponen Plumbing (Air Minum & Sistem Kabut/Embun)
- **Sistem Air Minum:** Tangki header 5–10 Liter bertutup rapat (food-grade, berwarna gelap/teduh agar tidak berlumut dan air tetap sejuk), pipa PVC 1/2" + **Nipple Drinker Ayam Petelur (360° stainless + mangkok penampung tetesan)**, selang PU/PE 8 mm, *check valve* (katup satu arah) agar air tidak balik ke pompa, dan pompa celup/diafragma 12V food-grade.
- **Sistem Penyemprot Embun (Misting):** Pompa diafragma DC 12V tekanan tinggi (min. 60–100 PSI, misal tipe 3210 / Sinleader mini), selang PU 6 mm, **Nozzle Mist Kuningan/Stainless lubang 0.2–0.3 mm (anti-drip)** agar menghasilkan kabut halus (bukan tetesan besar yang membasahi kotoran), serta **filter air inline 100 mesh** agar nozzle tidak mampet!

### 5.3 Komponen Mekanik & Biosekuriti Kandang Rumahan
- **Konstruksi Kandang:** Rangka baja ringan / holo galvanis / aluminium anti-karat; desain kandang baterai/modular (kapasitas 4–10 ekor untuk rumahan) dengan **lantai kawat miring (7–9°)** agar telur menggelinding otomatis keluar ke tempat aman (*roll-away egg tray*) sehingga telur bersih dan tidak dipatuk ayam.
- **Sistem Anti-Bau Perumahan:** **Baki kotoran model laci tarik (*slide-out dropping tray*)** dari plat galvanis/HDPE di bawah kandang + taburan **zeolit / sekam padi kering / kapur dolomit** + semprotan probiotik (EM4) berkala agar bau amonia nyaris nol.
- **Insulasi Atap:** Gunakan atap berinsulasi (*bubble aluminium foil* / spandek pasir) agar panas radiasi matahari tropis tidak membebani kipas & misting.
- **Kipas Khusus:** Gunakan **Exhaust Fan low-noise** (atau kipas DC 12V brushless 12–14 cm beberapa unit) yang dipasang menghisap udara keluar di sisi atas belakang, dengan ventilasi masuk (*inlet*) di sisi depan bawah yang dipasangi kawat kasa anti-nyamuk/tikus/kucing.

### 5.4 Komponen Software & Infrastruktur Web (`banuamanu.id`)
- **Backend API & Database:** REST API HTTPS (Laravel / Node.js / Next.js + PostgreSQL atau MySQL/InfluxDB) di `https://www.banuamanu.id/` (spesifikasi lengkap lihat `docs/03_SPESIFIKASI_API_BANUAMANU.md`).
- **Sistem Notifikasi:** Integrasi bot **Telegram** atau **WhatsApp Gateway** (misal Fonnte / Wablas) dari server `banuamanu.id` untuk peringatan suhu tinggi, amonia bahaya, air minum kosong/pompa error, dan perangkat offline.

---

## 6. Tahapan Pelaksanaan Proyek (Roadmap Terstruktur)

| Fase | Nama Tahap | Target & Deliverables Utama | Kriteria Lulus (Definition of Done) |
|---|---|---|---|
| **Fase 1** | **Finalisasi Hardware & Pengadaan Komponen** | Melengkapi BOM v2.0 (JSN-SR04T, Float Switch, Flyback Diode 1N5408, PSU 12V 5A–10A, Nozzle Mist 0.2mm, Nipple Drinker, Box IP65). | Seluruh komponen lengkap, lolos uji multimeter (tegangan Buck 5.0V tepat, tidak ada short). |
| **Fase 2** | **Perakitan Panel Kontrol & Uji Bench (Meja)** | Merakit rangkaian di dalam Box Panel IP65 sesuai Peta Pin v2.0; upload `ESP32_MainController` & `Arduino_RelayController`. | Semua 4x DS18B20, DHT(V182), Gas MQ, Ultrasonik terbaca stabil di Serial Monitor; perintah UART 2-arah & Heartbeat Watchdog teruji; uji pemutusan kabel ESP32 mematikan pompa dalam 30 detik. |
| **Fase 3** | **Integrasi Website `banuamanu.id`** | Mengaktifkan endpoint API `/api/v1/telemetry` & `/api/v1/config` di `banuamanu.id`; menguji WiFiManager Captive Portal & pengiriman JSON HTTPS. | Data tampil real-time di web; ubah setpoint/mode Manual-Auto dari web berhasil dieksekusi kandang dalam ≤30 detik; tes matikan Wi-Fi membuktikan otomatisasi tetap berjalan lokal. |
| **Fase 4** | **Konstruksi Fisik Kandang & Plumbing** | Pemasangan kipas, jalur misting (uji semprotan halus tidak membasahi lantai), tangki air minum + nipple drinker, baki kotoran, dan penempatan 4 probe DS18B20 + pelindung DHT/MQ. | Tidak ada kebocoran air; nozzle menghasilkan embun halus; semua kabel rapi dalam conduit dan aman dari patukan ayam. |
| **Fase 5** | **Kalibrasi Lapangan & Burn-In Test (72 Jam)** | Kalibrasi tinggi kosong/penuh tangki ultrasonik, baseline udara bersih MQ-135/137, dan uji nyala nonstop 3 hari (tanpa ayam dulu) memantau kestabilan suhu Buck Converter & EMI beban AC/DC. | 72 jam nonstop 0 crash/reboot liar; suhu PSU & Buck Converter aman (<55°C); pompa air berhenti tepat saat penuh & memicu fault saat selang disimulasikan kering. |
| **Fase 6** | **Uji Coba dengan Ayam Petelur & Evaluasi Produksi** | Memasukkan ayam petelur pullet/layer (misal 4–6 ekor), mencatat grafik suhu/RH/THI/amonia, konsumsi air, bau sekitar rumah, dan tingkat produksi telur harian (HDP) selama 2–4 minggu. | Suhu & THI terkendali, bau minim, produksi telur stabil, siap didokumentasikan atau dikembangkan ke versi PCB v2 / produksi rumahan. |

---

*Lihat dokumen pelengkap lainnya di folder `docs/` dan root repositori:*
- [`docs/BOM_v2_Lengkap.csv`](BOM_v2_Lengkap.csv) — Daftar komponen lengkap v2.0 beserta estimasi biaya.
- [`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md) — Panduan wiring, kalibrasi, operasional pengguna rumahan, dan troubleshooting.
- [`docs/03_SPESIFIKASI_API_BANUAMANU.md`](03_SPESIFIKASI_API_BANUAMANU.md) — Kontrak API JSON, skema database, dan panduan integrasi website `https://www.banuamanu.id/`.
- [`docs/04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md`](04_KONFIGURASI_GITHUB_DAN_WORKFLOW.md) — Panduan Git, konfigurasi GitHub, CI/CD GitHub Actions, manajemen kredensial, dan alur rilis.
- [`README.md`](../README.md), [`CONTRIBUTING.md`](../CONTRIBUTING.md), [`SECURITY.md`](../SECURITY.md), [`CHANGELOG.md`](../CHANGELOG.md) — Dokumen standar repositori GitHub.
