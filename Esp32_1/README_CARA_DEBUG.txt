========================================================================
PANDUAN DEBUGGING PER KOMPONEN — FOLDER Esp32_1 (BANUAMANU v2.1)
========================================================================

ATURAN PENTING ARDUINO IDE:
Semua file .ino di dalam 1 folder digabung saat kompilasi!
Karena itu, HANYA 1 FILE .ino YANG BOLEH AKTIF (TIDAK DIKOMENTARI) dalam
satu waktu.

CARA CEPAT BERPINDAH FILE DEBUG DI ARDUINO IDE:
1. Buka tab file yang sedang aktif (saat ini: Esp32_1.ino) -> tekan Ctrl+A lalu Ctrl+/
   (untuk mengomentari semua baris dengan //).
2. Buka tab komponen yang ingin diuji -> tekan Ctrl+A lalu Ctrl+/
   (untuk mengaktifkan kode).
3. Klik Upload -> Buka Serial Monitor pada 115200 bps (Line Ending: Newline).

DAFTAR LENGKAP FILE DEBUG DI FOLDER Esp32_1:
------------------------------------------------------------------------
[File Lama / Bawaan Awal]
1. Esp32_1.ino                        : Uji kirim perintah UART lama ke Uno (R1..R4, ALL) [AKTIF SAAT INI]
2. SensorSuhuWaterProff.ino           : Uji 1x DS18B20 Waterproof (Pin D4, Pull-up 4.7kOhm)
3. Sensor_Suhu.ino                    : Uji 1x DHT tunggal (Pin D33)
4. sensor_gas.ino                     : Uji 1x Sensor Gas MQ-135 / MQ-137 (Pin D32 ADC1)

[File Baru — Lengkap Sesuai Firmware v2.1]
5. Test_4x_DHT.ino                    : Uji 4x DHT sekaligus (D33, D18, D19, D21) + Rata-rata + THI + Deteksi anomali V182
6. Test_Ultrasonic_AirMinum.ino       : Uji & Kalibrasi JSN-SR04T / HC-SR04 (D25 TRIG, D26 ECHO + Divider 1k/2k)
7. Test_FloatSwitch_dan_TombolReset.ino: Uji Magnetic Float Switch (D27) & Tombol Reset Wi-Fi (D14)
8. Test_UART2_Arduino_Relay_v2.ino    : Uji interaktif UART2 (D16/D17) ke Arduino Safety Controller v2.0 (SET/PING/STATUS)
9. Test_Relay_Langsung_ESP32.ino      : Uji modul Relay 4-Ch langsung dari ESP32 (D23, D22, D16, D17) tanpa Arduino
10. Test_WiFi_AP_WebLokal.ino         : Uji Hotspot AP lokal (192.168.4.1) & Scan kekuatan sinyal Wi-Fi 2.4 GHz sekitar
11. Test_Gabungan_Semua_Sensor.ino    : Uji semua sensor v2.1 bersamaan di Serial Monitor (tanpa Wi-Fi & tanpa Relay)
------------------------------------------------------------------------

CATATAN PIN V2.1 (RINGKASAN CEPAT):
- 4x DHT         : D33 (#1), D18 (#2), D19 (#3), D21 (#4) [VCC 3.3V]
- 1x DS18B20     : D4 [VCC 3.3V + Pull-Up 4.7kOhm dicabang ke 3.3V]
- Gas MQ (AO)    : D32 [VCC 5V, AO lewat Voltage Divider 1k & 2k]
- Ultrasonik     : D25 (TRIG), D26 (ECHO lewat Voltage Divider 1k & 2k)
- Float / Reset  : D27 (Float Switch -> GND), D14 (Tombol Reset -> GND)
- UART2 Arduino  : D16 (RX2 <- Divider <- TX Ard), D17 (TX2 -> RX Ard)
========================================================================
