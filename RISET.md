---
title: BanuaManu Smart Layer Coop — Sistem IoT Kandang Ayam Petelur Pintar Dual-MCU
category: LAINNYA # Pilih: PEBETA | RATARO | NANOPA | SCADA | LAINNYA
year: "2026"
authors: Muhammad Qhiran (Qhiran11), Tim Pengembang BanuaManu.id
description: Sistem kendali iklim mikro, suplai air minum otomatis anti-kering, dan fotoperiod berbasis Dual-MCU (ESP32 + Arduino Safety Controller) yang beroperasi Offline-First dan terintegrasi ke platform web BanuaManu.id.
tags: [ESP32, Arduino, IoT, Smart Farming, KiCad, Dual-MCU, Watchdog, REST API]
status: ongoing # published | ongoing | archived
version: v2.1.0
cover: "" # Opsional: isi ./docs/cover.png setelah foto prototipe/panel tersedia
demo_url: "https://www.banuamanu.id/"
---

# BanuaManu Smart Layer Coop — Sistem IoT Kandang Ayam Petelur Pintar Dual-MCU

> Dokumen `RISET.md` ini dirancang khusus untuk ditampilkan pada portal **Inovasi & Riset UKM Robotech Tadulako** (terpisah dari `README.md` teknis di GitHub).

## 1. Latar Belakang & Tujuan

Budidaya ayam petelur skala pribadi/rumahan (*urban backyard layer farming*) di wilayah beriklim tropis Indonesia (seperti Kota Palu dan sekitarnya) menghadapi tantangan lingkungan yang krusial: **suhu udara siang hari yang sering melampaui 30°C disertai kelembapan tinggi**. Pada ayam petelur dewasa (*layer* >18 minggu), kondisi *heat stress* (THI ≥ 76), kualitas udara buruk akibat gas amonia ($NH_3$ > 20 ppm), keterlambatan pengisian air minum, serta durasi pencahayaan (*fotoperiod*) yang tidak konsisten dapat menurunkan produktivitas telur (*Hen-Day Production*) secara drastis dan memicu cangkang telur tipis.

Sementara itu, banyak prototipe kandang pintar DIY masih rentan mengalami kegagalan di lapangan: penyemprotan embun terus-menerus yang memicu efek sauna dan bau amonia, pompa air terbakar karena *dry-run* atau banjir saat kontroler *hang*, hingga gangguan *brownout*/reset mikrokontroler akibat lonjakan arus balik (*back-EMF*) beban induktif.

**Tujuan Riset & Pengembangan:**
1. Merancang arsitektur **Dual-MCU (*Edge Offline-First*)** yang memisahkan akuisisi sensor/IoT pada **ESP32** dan eksekusi aktuator ber-watchdog pada **Arduino Safety Controller**.
2. Menerapkan kendali iklim berbasis **THI (*Temperature-Humidity Index*)**, **Staged Cooling**, **Pulse Misting + RH Interlock (< 75%)**, **suplai air minum berbasis Median Filter + Anti-Dry-Run**, serta **Fotoperiod otomatis 15,5 jam/hari (NTP)**.
3. Menyediakan standar keselamatan listrik rumah tangga (**MCB 2A**, **RC Snubber**, **Dioda Flyback 1N5408**, **3x Voltage Divider 1k/2k**, dan **Box Panel IP65**) beserta integrasi web **[https://www.banuamanu.id/](https://www.banuamanu.id/)**.

## 2. Arsitektur Sistem

| Subsistem | Komponen / Stack | Keterangan |
| :--- | :--- | :--- |
| **Kontroler Utama (IoT & Logika)** | ESP32 Dev Module (30-Pin), Arduino C++ (Modular 9 Tab `.ino` + `web_ui.h`) | Akuisisi sensor non-blocking, kalkulasi THI, otomatisasi *Offline-First*, Local Web Server HP (`192.168.4.1`), mDNS, NTP, NVS, Task WDT 30 dtk, & HTTPS Client. |
| **Eksekutor & Safety Controller** | Arduino Mega 2560 (`Serial1`) / Arduino Uno (`SoftwareSerial`) | Kontrol 4-Ch Relay optocoupler via protokol atomic `SET/ACK`, AVR Hardware WDT 4 dtk, Heartbeat Fail-Safe 30 dtk, & *latched pump cutoff* independen. |
| **Sensor Lingkungan & Air** | **4x DHT11** (D33/D18/D19/D21), **1x DS18B20 Waterproof** (D4), Gas MQ-135/MQ-137, Ultrasonik JSN-SR04T + Float Switch | Pemetaan suhu & kelembapan 4 zona kandang (*fault-tolerant*), suhu air minum tangki, indeks amonia (`ADC1` GPIO 32), dan tinggi air tangki anti-kondensasi. |
| **Aktuator & Proteksi Listrik** | Pompa Mist 12V (`R1`), Kipas Exhaust (`R2`), Pompa Minum 12V (`R3`), Lampu LED Fotoperiod (`R4`) | MCB 1P 2A, PSU 12V 5A–10A, Buck Converter 5.00V, 2x Dioda Flyback `1N5408`, 2x RC Snubber AC 220V, dan 3x Voltage Divider `1kΩ/2kΩ`. |
| **Desain ECAD & Platform Web** | KiCad 7+, REST API HTTPS (`POST /api/v1/telemetry`), PostgreSQL/MySQL | Skema rangkaian dengan aturan *clearance* AC 220V ≥ 3 mm, telemetri + *remote config piggyback* tiap 20 detik ke `banuamanu.id`. |

## 3. Metode & Implementasi

Sistem menerapkan kendali adaptif berlapis di sisi *edge* (`ESP32_MainController/03_sensors.ino` & `04_automation.ino`) sehingga tetap beroperasi aman walau koneksi internet terputus:

1. **Kalkulasi THI Unggas & Fault-Tolerant Multi-Sensor:** Rata-rata suhu & kelembapan kandang dihitung dari 4 sensor DHT11 (`D33, D18, D19, D21`) dengan pengecualian otomatis sensor yang error serta 1x probe DS18B20 waterproof (`D4`) untuk suhu air minum / fallback suhu.
2. **Staged Cooling + Pulse Misting ber-RH Interlock:** Kipas menyala terlebih dahulu saat suhu ≥ 28°C / THI ≥ 72 / RH ≥ 80% / gas waspada; penyemprotan embun hanya aktif dalam siklus pulsa (12 dtk ON / 180 dtk OFF) apabila suhu ≥ 30°C **dan** kelembapan < 75% **dan** pompa minum tidak aktif.
3. **Proteksi Tangki Air Minum (Median Filter + Anti-Dry-Run):** Mengambil median dari 7 ping ultrasonik untuk menolak gangguan embun, mematikan pompa lewat hysteresis (25%–85%), *Magnetic Float Switch*, deteksi *dry-run* (air tidak naik ≥ 2% dalam 25 dtk), dan timeout keras 60 detik.

```cpp
// Cuplikan inti: Kalkulasi THI & Pulse Misting ber-Interlock Kelembapan (ESP32_MainController)
float computePoultryTHI(float tempC, float rhPct) {
  return (1.8f * tempC + 32.0f) - (0.55f - 0.0055f * rhPct) * (1.8f * tempC - 26.0f);
}

bool shouldStartMistPulse(float tempAvg, float rhPct, bool dhtOk,
                          bool inCooldown, bool waterPumpActive) {
  bool tempHot      = (!isnan(tempAvg) && tempAvg >= cfg.mistTempOn);
  bool rhAllowsMist = (dhtOk && rhPct < cfg.mistMaxRh); // Blokir jika RH >= 75% (anti-sauna)
  return (!inCooldown && tempHot && rhAllowsMist && !waterPumpActive);
}
```

Sebagai lapisan keselamatan kedua (*independent fail-safe*), apabila komunikasi heartbeat UART dari ESP32 terputus selama > 30 detik, **Arduino Relay Safety Controller** secara otomatis memaksa **Pompa Mist (`R1`) dan Pompa Air Minum (`R3`) MATI** (mencegah banjir & pompa terbakar) sembari menyalakan **Kipas Exhaust (`R2`) ON** (mencegah ayam mengalami *heat stroke*).

## 4. Hasil Pengujian

- [x] **Desain Skema & Proteksi ECAD (v1.0):** Skema rangkaian 28 simbol di KiCad 7 (`Kandang_Ayam_IoT.kicad_sch`) dengan aturan *clearance* AC 220V ≥ 3 mm, MCB 2A, RC Snubber, dan Voltage Divider 1k/2k.
- [x] **Validasi Sensor Lapangan & Log Troubleshooting:** Pengujian DS18B20, MQ-135, dan identifikasi anomali modul **DHT11 cangkang biru PCB V182** yang ternyata menggunakan protokol 16-bit `DHT22`.
- [x] **Refaktor Firmware Produksi v2.0 & Verifikasi CI:** Pemecahan firmware ESP32 menjadi 8 modul `.ino` terstruktur, perbaikan bug pin UART terbalik (`RX2=16, TX2=17`), implementasi Arduino Fail-Safe (Uno & Mega), serta pipeline GitHub Actions CI/CD.
- [ ] **Revisi Skema KiCad v2.0 & Perakitan Box Panel IP65:** Penambahan jalur JSN-SR04T, Float Switch (`D27`), Dioda Flyback `1N5408`, dan upgrade PSU 12V 5A–10A.
- [ ] **Uji Burn-In 72 Jam & Validasi Lapangan Ayam Petelur:** Pengujian kestabilan nonstop 3 hari, integrasi live endpoint `banuamanu.id`, serta evaluasi korelasi THI terhadap produksi telur harian (HDP%).

## 5. Dokumentasi & Media

```mermaid
flowchart LR
    S["Sensor Kandang v2.1<br/>4x DHT11 • 1x DS18B20<br/>MQ-135 • JSN-SR04T"] --> ESP["ESP32 Controller<br/>THI • Offline-First<br/>Web Lokal 192.168.4.1"]
    ESP <-->|"UART2 9600 bps<br/>SET/ACK + Heartbeat"| ARD["Arduino Safety<br/>AVR WDT 4s<br/>Fail-Safe 30s"]
    ARD --> ACT["4-Ch Relay<br/>Mist • Kipas<br/>Pompa Air • Lampu"]
    ESP <-->|"Wi-Fi AP / HTTPS"| WEB["Browser HP Lokal &<br/>banuamanu.id"]
```

- **Dokumentasi Analisis & Roadmap:** [`docs/01_ANALISIS_DAN_RENCANA_MATANG.md`](docs/01_ANALISIS_DAN_RENCANA_MATANG.md)
- **Panduan Perakitan, Kalibrasi & Troubleshooting:** [`docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md`](docs/02_PANDUAN_PENGGUNAAN_DAN_INSTALASI.md)
- **Spesifikasi REST API & Skema Database:** [`docs/03_SPESIFIKASI_API_BANUAMANU.md`](docs/03_SPESIFIKASI_API_BANUAMANU.md)
- **Gambar Rangkaian & Peta Pin HD (v2.1):** [`hardware/schematics/`](hardware/schematics/) & [`hardware/bom/BOM_v2.1_Lengkap.csv`](hardware/bom/BOM_v2.1_Lengkap.csv)
- **Skema Elektronika KiCad 7+ (Arsip v1.0):** [`3dDesign/Kandang_Ayam_IoT_KiCad/`](3dDesign/Kandang_Ayam_IoT_KiCad/) & [`docs/BOM_v2_Lengkap.csv`](docs/BOM_v2_Lengkap.csv)
- **Laporan Teknis Awal v1.0 (PDF):** [Dokumentasi Teknis Pengembangan Proyek IoT Kandang Ayam](Dokumentasi%20Teknis%20Pengembangan%20Proyek%20IoT%20Kandang%20Ayam%20%28ESP32%20%26%20Arduino%29.pdf)

> *Catatan Media:* Tambahkan foto box panel IP65 atau kandang prototipe ke `docs/cover.png`, lalu ubah kolom `cover: "./docs/cover.png"` pada frontmatter di atas agar tampil otomatis sebagai *thumbnail* di katalog portal Robotech Tadulako.

## 6. Tim & Referensi

- **Divisi:** LAINNYA *(Riset Internal IoT, Sistem Tertanam & Smart Poultry)*
- **Laboratorium:** Sekretariat UKM Robotech Tadulako, Universitas Tadulako, Palu
- **Platform Integrasi:** [https://www.banuamanu.id/](https://www.banuamanu.id/)
- **Repositori GitHub:** [https://github.com/Qhiran11/IoTKandangAyam](https://github.com/Qhiran11/IoTKandangAyam)
- **Referensi Teknis & Biologis:**
  1. Hy-Line International & Hendrix Genetics — *Commercial Layer Management Guide (Thermal Comfort, THI & Photoperiod Standards)*.
  2. Medion Indonesia — *Manajemen Kandang Closed-House Ayam Petelur di Iklim Tropis*.
  3. Espressif Systems — *ESP32 Technical Reference Manual & Arduino-ESP32 Task Watchdog API*.
  4. KiCad EDA — *High-Voltage Creepage & Clearance Design Rules (IPC-2221)*.
