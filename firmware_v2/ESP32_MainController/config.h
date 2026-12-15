#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// Opsional: Muat kredensial rahasia lokal dari secrets.h jika tersedia
// (Salin secrets.h.example -> secrets.h; file secrets.h diabaikan oleh .gitignore)
#ifdef __has_include
  #if __has_include("secrets.h")
    #include "secrets.h"
  #endif
#endif

// ============================================================================
// 1. IDENTITAS PERANGKAT & SERVER WEBSITE BANUAMANU.ID
// ============================================================================
#define FIRMWARE_VERSION    "2.0.0-banuamanu"
#ifndef DEVICE_ID
  #define DEVICE_ID         "BM-COOP-001"           // ID unik tiap kandang (ubah di secrets.h atau portal Wi-Fi)
#endif
#ifndef DEVICE_API_KEY
  #define DEVICE_API_KEY    "GANTI_DENGAN_API_KEY_BANUAMANU" // Bearer Token dari banuamanu.id (isi di secrets.h!)
#endif

// Endpoint REST API Website banuamanu.id (lihat docs/03_SPESIFIKASI_API_BANUAMANU.md)
#define API_TELEMETRY_URL   "https://www.banuamanu.id/api/v1/telemetry"

// Keamanan HTTPS:
// - true  : lewati verifikasi sertifikat CA (mudah untuk uji coba awal)
// - false : verifikasi ketat memakai ROOT_CA_CERT (WAJIB untuk produksi komersial!)
#define HTTPS_SKIP_CERT_VERIFY true

// Root CA Let's Encrypt (ISRG Root X1) - aktif jika HTTPS_SKIP_CERT_VERIFY = false
static const char* ROOT_CA_CERT = \
"-----BEGIN CERTIFICATE-----\n" \
"MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw\n" \
"TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh\n" \
"cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4\n" \
"WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu\n" \
"ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY\n" \
"MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc\n" \
"h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+\n" \
"0TM8ukj13Xnfs7j/NaOknlpOBrpZ1uxXLSWDSh4z94b3J29L0C75l9t4i9d2zK3F\n" \
"-----END CERTIFICATE-----\n";
// Catatan: Saat produksi, unduh sertifikat ISRG Root X1 lengkap resmi dari https://letsencrypt.org/certificates/

// ============================================================================
// 2. KONFIGURASI WI-FI (PRODUK RUMAHAN PLUG-AND-PLAY)
// ============================================================================
// true  = Gunakan WiFiManager (ESP32 membuat hotspot "BanuaManu-Setup" jika Wi-Fi belum diset)
// false = Gunakan SSID & Password statis di bawah (untuk uji meja cepat)
#define USE_WIFI_MANAGER    true
#define AP_SETUP_SSID       "BanuaManu-Coop-Setup"
#ifndef AP_SETUP_PASSWORD
  #define AP_SETUP_PASSWORD "banuamanu123"
#endif
#define AP_PORTAL_TIMEOUT_S 120   // Jika 2 menit tidak diset, lanjut mode OFFLINE-FIRST!

#ifndef STATIC_WIFI_SSID
  #define STATIC_WIFI_SSID  "NAMA_WIFI_RUMAH"
#endif
#ifndef STATIC_WIFI_PASS
  #define STATIC_WIFI_PASS  "PASSWORD_WIFI_RUMAH"
#endif

// Zona Waktu Indonesia (WIB = +7*3600 = 25200, WITA = 28800, WIT = 32400)
#define NTP_SERVER_1        "pool.ntp.org"
#define NTP_SERVER_2        "time.google.com"
#define GMT_OFFSET_SEC      28800 // Default WITA (+8). Ubah ke 25200 untuk WIB (+7)
#define DAYLIGHT_OFFSET_SEC 0

// ============================================================================
// 3. MODE ARSITEKTUR KONTROLER RELAY
// ============================================================================
// true  = Dual-Controller (ESP32 -> UART2 -> Arduino Mega/Uno Relay Safety Controller) [DEFAULT v2.0]
// false = Single-Controller (ESP32 mengendalikan modul relay langsung tanpa Arduino)
#define USE_ARDUINO_SLAVE   true

// Jika USE_ARDUINO_SLAVE = false, tentukan pin relay langsung pada ESP32 (semua non-strapping!):
#define DIRECT_RELAY1_PIN   23    // Pompa Embun/Mist
#define DIRECT_RELAY2_PIN   22    // Kipas Exhaust
#define DIRECT_RELAY3_PIN   16    // Pompa Air Minum (bebas karena UART2 tidak dipakai)
#define DIRECT_RELAY4_PIN   17    // Lampu Fotoperiod (bebas karena UART2 tidak dipakai)
#define DIRECT_RELAY_ACTIVE_LOW true

// ============================================================================
// 4. PETA PIN FINAL ESP32 DEV MODULE (BEBAS KONFLIK WI-FI & BOOT)
// ============================================================================
// 4x Sensor Suhu Waterproof DS18B20 (Wajib Pull-Up 4.7 kOhm ke +3.3V per pin)
#define PIN_DS18_ZONA1      4     // D4  : Zona Kiri / Inlet Udara
#define PIN_DS18_ZONA2      18    // D18 : Zona Tengah (Level Kepala Ayam)
#define PIN_DS18_ZONA3      19    // D19 : Zona Kanan / Exhaust / Rak Atas
#define PIN_DS18_AIR_LUAR   21    // D21 : Suhu Air Minum (dicelup di tangki) atau Suhu Luar

// Sensor Suhu & Kelembapan Udara (Modul PCB V182 -> protokol 16-bit DHT22!)
#define PIN_DHT             33    // D33 : VCC 3.3V (urutan PCB V182: +, out, -)
#define DHT_SENSOR_TYPE     DHT22 // PENTING: Modul V182 biru menggunakan protokol DHT22!

// Sensor Gas Amonia / Kualitas Udara (MQ-135 / MQ-137)
#define PIN_GAS_AO          32    // D32 : ADC1_CH4 (100% aman saat Wi-Fi aktif). WAJIB Voltage Divider 1k & 2k!

// Sensor Jarak Ultrasonik Tangki Air Minum (JSN-SR04T Waterproof / HC-SR04)
#define PIN_US_TRIG         25    // D25 : Output Trigger
#define PIN_US_ECHO         26    // D26 : Input Echo (WAJIB Voltage Divider 1k & 2k jika modul 5V!)

// Pengaman Tambahan (Opsional)
#define USE_FLOAT_SWITCH    false // Ubah ke true jika memasang Magnetic Float Switch di tangki air minum
#define PIN_FLOAT_FULL      27    // D27 : INPUT_PULLUP -> GND saat tangki penuh (LOW = PENUH)
#define PIN_BTN_WIFI_RESET  14    // D14 : Tahan 5 detik saat hidup untuk reset Wi-Fi (INPUT_PULLUP)

// Komunikasi Serial UART2 ke Arduino (BUG PIN TERBALIK SUDAH DIPERBAIKI!)
#define PIN_UART_RX2        16    // D16 (RX2) <- Dari TX Arduino (lewat Voltage Divider 1k & 2k)
#define PIN_UART_TX2        17    // D17 (TX2) -> Ke RX Arduino (langsung)
#define UART_BAUDRATE       9600

// ============================================================================
// 5. KALIBRASI TANGKI AIR MINUM (SENSOR ULTRASONIK)
// ============================================================================
// Ukur dengan penggaris dari muka sensor ultrasonik ke permukaan air!
// PERHATIAN JSN-SR04T: memiliki blind-spot ~20-25 cm, pasang sensor minimal 25 cm di atas level air 100%!
#define DEFAULT_TANK_FULL_CM    25.0f // Jarak (cm) saat air PENUH (100%)
#define DEFAULT_TANK_EMPTY_CM   55.0f // Jarak (cm) saat air HABIS (0%) -> contoh tinggi air efektif 30 cm
#define US_MIN_VALID_CM         15.0f // Jika pakai HC-SR04 bisa diturunkan ke 3.0f
#define US_MAX_VALID_CM         200.0f

// ============================================================================
// 6. AMBANG BATAS DEFAULT AYAM PETELUR (IKLIM TROPIS INDONESIA)
//    Semua nilai ini bisa diubah dari jarak jauh melalui web banuamanu.id!
// ============================================================================
// Kipas Exhaust (Relay 2) — Hysteresis
#define DEFAULT_FAN_TEMP_ON       28.0f // Nyala jika suhu rata-rata >= 28.0 C
#define DEFAULT_FAN_TEMP_OFF      26.5f // Mati jika suhu <= 26.5 C
#define DEFAULT_FAN_THI_ON        72.0f // Nyala jika THI >= 72
#define DEFAULT_FAN_THI_OFF       70.0f // Mati jika THI <= 70
#define DEFAULT_FAN_RH_ON         80.0f // Nyala buang lembap jika RH >= 80%
#define DEFAULT_FAN_RH_OFF        74.0f // Mati jika RH <= 74%

// Sensor Gas MQ (ADC 12-bit: 0 - 4095) — Kalibrasi di udara bersih terlebih dahulu
#define GAS_PREHEAT_MS            60000UL // 60 detik preheating setelah nyala (abaikan alarm gas)
#define DEFAULT_GAS_WARN_ADC      1500    // Mulai bau / waspada -> nyalakan kipas exhaust
#define DEFAULT_GAS_DANGER_ADC    2400    // Bahaya amonia tinggi -> kipas + alert kritis web
#define DEFAULT_GAS_SAFE_ADC      1200    // Hysteresis kipas mati saat gas kembali turun

// Penyemprot Embun / Misting (Relay 1) — Pulse Mode + Interlock Kelembapan!
#define DEFAULT_MIST_TEMP_ON      30.0f // Hanya nyala jika suhu >= 30.0 C
#define DEFAULT_MIST_TEMP_OFF     28.5f // Berhenti jika suhu <= 28.5 C
#define DEFAULT_MIST_MAX_RH       75.0f // BLOKIR misting jika RH >= 75% (cegah efek sauna & amonia!)
#define DEFAULT_MIST_ON_SEC       12    // Durasi semprot aktif (detik)
#define DEFAULT_MIST_COOLDOWN_SEC 180   // Jeda penguapan antar semprot (detik = 3 menit)

// Pompa Pengisi Air Minum (Relay 3) — Hysteresis + Anti-Dry-Run Timeout
#define DEFAULT_WATER_LOW_PCT     25.0f // Mulai isi jika level air <= 25%
#define DEFAULT_WATER_HIGH_PCT    85.0f // Berhenti isi jika level air >= 85%
#define DEFAULT_PUMP_MAX_RUN_SEC  60    // Timeout darurat: matikan pompa jika > 60 detik tidak penuh!

// Lampu Fotoperiod Ayam Petelur (Relay 4) — Total Cahaya Target ~15.5 Jam (05:00 - 20:30)
// Suplemen pagi: 05:00 - 06:30 | Suplemen sore/malam: 17:30 - 20:30
#define DEFAULT_LIGHT_MORN_START  300   // 05:00 (dalam menit dari 00:00 -> 5*60)
#define DEFAULT_LIGHT_MORN_END    390   // 06:30 (6*60 + 30)
#define DEFAULT_LIGHT_EVE_START   1050  // 17:30 (17*60 + 30)
#define DEFAULT_LIGHT_EVE_END     1230  // 20:30 (20*60 + 30)

// ============================================================================
// 7. INTERVAL WAKTU SISTEM (NON-BLOCKING)
// ============================================================================
#define SENSOR_INTERVAL_MS        3000UL  // Baca sensor tiap 3 detik
#define UART_HEARTBEAT_MS         5000UL  // Kirim heartbeat/sync ke Arduino tiap 5 detik
#define TELEMETRY_INTERVAL_MS     20000UL // Kirim data ke banuamanu.id tiap 20 detik
#define WIFI_RETRY_INTERVAL_MS    30000UL // Coba reconnect Wi-Fi tiap 30 detik jika putus
#define ESP_WDT_TIMEOUT_SEC       30      // Hardware Watchdog ESP32 (30 detik)

#endif // CONFIG_H
