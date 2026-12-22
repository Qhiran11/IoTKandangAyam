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
// 1. IDENTITAS PERANGKAT & SERVER WEBSITE BANUAMANU.ID (REVISI v2.1)
// ============================================================================
#define FIRMWARE_VERSION    "2.1.0-banuamanu"
#ifndef DEVICE_ID
  #define DEVICE_ID         "BM-COOP-001"           // ID unik tiap kandang (ubah di secrets.h atau web lokal)
#endif
#ifndef DEVICE_API_KEY
  #define DEVICE_API_KEY    "GANTI_DENGAN_API_KEY_BANUAMANU" // Bearer Token dari banuamanu.id (isi di secrets.h!)
#endif

// Endpoint REST API Website banuamanu.id (lihat docs/03_SPESIFIKASI_API_BANUAMANU.md)
#define API_TELEMETRY_URL   "https://www.banuamanu.id/api/v1/telemetry"

// false = Mode monitoring awal HANYA lewat Browser HP (192.168.4.1) tanpa kirim ke cloud dulu
// true  = Kirim otomatis ke https://www.banuamanu.id/ jika Wi-Fi rumah tersambung
// (Bisa diubah kapan saja langsung dari tab 'Pengaturan & Wi-Fi' di Browser HP!)
#define DEFAULT_CLOUD_ENABLED  false

// Keamanan HTTPS:
// - true  : lewati verifikasi sertifikat CA (mudah saat uji coba awal)
// - false : verifikasi ketat memakai ROOT_CA_CERT (WAJIB saat produksi komersial!)
#define HTTPS_SKIP_CERT_VERIFY true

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

// ============================================================================
// 2. MONITORING LOKAL DARI BROWSER HP (WI-FI ACCESS POINT + mDNS)
//    HP sambung ke Wi-Fi di bawah -> buka http://192.168.4.1 di Chrome/Safari!
// ============================================================================
#define LOCAL_AP_SSID       "BanuaManu-Coop-001"
#ifndef LOCAL_AP_PASSWORD
  #define LOCAL_AP_PASSWORD "banuamanu123"
#endif
#define MDNS_HOSTNAME       "banuamanu" // Akses http://banuamanu.local saat di Wi-Fi rumah

#ifndef DEFAULT_STA_SSID
  #define DEFAULT_STA_SSID  ""          // Kosongkan "" untuk mode lokal dulu; isi via Browser HP
#endif
#ifndef DEFAULT_STA_PASS
  #define DEFAULT_STA_PASS  ""
#endif

// Zona Waktu Indonesia (WIB = 25200, WITA = 28800, WIT = 32400)
#define NTP_SERVER_1        "pool.ntp.org"
#define NTP_SERVER_2        "time.google.com"
#define GMT_OFFSET_SEC      28800 // Default WITA (+8). Ubah ke 25200 untuk WIB (+7)
#define DAYLIGHT_OFFSET_SEC 0

// ============================================================================
// 3. MODE ARSITEKTUR KONTROLER RELAY
// ============================================================================
// true  = Dual-Controller (ESP32 -> UART2 -> Arduino Mega/Uno Relay Safety Controller)
// false = Single-Controller (ESP32 mengendalikan modul relay langsung tanpa Arduino)
#define USE_ARDUINO_SLAVE   true

// Jika USE_ARDUINO_SLAVE = false, pin relay langsung pada ESP32 (semua non-strapping!):
#define DIRECT_RELAY1_PIN   23    // Pompa Embun/Mist
#define DIRECT_RELAY2_PIN   22    // Kipas Exhaust
#define DIRECT_RELAY3_PIN   16    // Pompa Air Minum (bebas karena UART2 tidak dipakai)
#define DIRECT_RELAY4_PIN   17    // Lampu Fotoperiod (bebas karena UART2 tidak dipakai)
#define DIRECT_RELAY_ACTIVE_LOW true

// ============================================================================
// 4. PETA PIN FINAL ESP32 DEV MODULE v2.1 (4x DHT11 + 1x DS18B20 WATERPROOF)
// ============================================================================
// 4x Sensor Suhu & Kelembapan DHT11 (VCC +3.3V, kabel disarankan <= 1.5 - 2 meter)
#define PIN_DHT_ZONA1       33    // D33 : Zona 1 — Kiri / Inlet Udara
#define PIN_DHT_ZONA2       18    // D18 : Zona 2 — Tengah (Level Kepala Ayam)
#define PIN_DHT_ZONA3       19    // D19 : Zona 3 — Kanan / Exhaust
#define PIN_DHT_ZONA4       21    // D21 : Zona 4 — Atas / Pembanding Luar

// PENTING (Log Pengujian v1.0 Bab 5.2):
// Jika salah satu modul DHT11 Anda adalah cangkang biru PCB V182 (terbaca 1.50°C / 24.1%),
// ubah tipe sensor tersebut di bawah ini dari DHT11 menjadi DHT22!
#define DHT1_TYPE           DHT11
#define DHT2_TYPE           DHT11
#define DHT3_TYPE           DHT11
#define DHT4_TYPE           DHT11

// Apakah DHT Zona 4 dipasang DI DALAM kandang (true) atau DI LUAR sebagai pembanding (false)?
#define DHT4_INSIDE_COOP    true

// 1x Sensor Suhu Waterproof DS18B20 (WAJIB Resistor Pull-Up 4.7 kOhm dicabang ke +3.3V!)
#define PIN_DS18_WATERPROOF 4     // D4  : Suhu Air Minum (dicelup tangki) atau Zona Basah/Mist
// false = dipasang di tangki air minum (tidak dicampur ke rata-rata suhu udara kandang)
// true  = dipasang di dalam kandang sebagai referensi suhu udara basah (ikut rata-rata kandang)
#define DS18_INCLUDE_IN_COOP_AVG false

// Sensor Gas Amonia / Kualitas Udara (MQ-135 / MQ-137)
#define PIN_GAS_AO          32    // D32 : ADC1_CH4 (100% aman saat Wi-Fi aktif). WAJIB Voltage Divider 1k & 2k!

// Sensor Jarak Ultrasonik Tangki Air Minum (JSN-SR04T Waterproof / HC-SR04)
#define PIN_US_TRIG         25    // D25 : Output Trigger
#define PIN_US_ECHO         26    // D26 : Input Echo (WAJIB Voltage Divider 1k & 2k jika modul 5V!)

// Pengaman Tambahan (Opsional)
#define USE_FLOAT_SWITCH    false // Ubah true jika memasang Magnetic Float Switch di tangki minum
#define PIN_FLOAT_FULL      27    // D27 : INPUT_PULLUP -> GND saat tangki penuh (LOW = PENUH)
#define PIN_BTN_WIFI_RESET  14    // D14 : Tahan 5 detik untuk reset Wi-Fi STA ke default (INPUT_PULLUP)

// Komunikasi Serial UART2 ke Arduino (RX2 = D16, TX2 = D17)
#define PIN_UART_RX2        17    // D16 (RX2) <- Dari TX Arduino (lewat Voltage Divider 1k & 2k)
#define PIN_UART_TX2        16    // D17 (TX2) -> Ke RX Arduino (langsung)
#define UART_BAUDRATE       9600

// ============================================================================
// 5. KALIBRASI TANGKI AIR MINUM (SENSOR ULTRASONIK)
// ============================================================================
// PERHATIAN JSN-SR04T: blind-spot ~20-25 cm -> pasang probe minimal 25 cm di atas permukaan air 100%!
#define DEFAULT_TANK_FULL_CM    25.0f // Jarak (cm) saat air PENUH (100%)
#define DEFAULT_TANK_EMPTY_CM   55.0f // Jarak (cm) saat air HABIS (0%)
#define US_MIN_VALID_CM         15.0f // Turunkan ke 3.0f jika sementara memakai HC-SR04 biasa
#define US_MAX_VALID_CM         200.0f

// ============================================================================
// 6. AMBANG BATAS DEFAULT AYAM PETELUR (IKLIM TROPIS INDONESIA)
// ============================================================================
// Kipas Exhaust (Relay 2) — Hysteresis
#define DEFAULT_FAN_TEMP_ON       28.0f
#define DEFAULT_FAN_TEMP_OFF      26.5f
#define DEFAULT_FAN_THI_ON        72.0f
#define DEFAULT_FAN_THI_OFF       70.0f
#define DEFAULT_FAN_RH_ON         80.0f
#define DEFAULT_FAN_RH_OFF        74.0f

// Sensor Gas MQ (ADC 12-bit: 0 - 4095)
#define GAS_PREHEAT_MS            60000UL // 60 detik preheating setelah nyala
#define DEFAULT_GAS_WARN_ADC      1500
#define DEFAULT_GAS_DANGER_ADC    2400
#define DEFAULT_GAS_SAFE_ADC      1200

// Penyemprot Embun / Misting (Relay 1) — Pulse Mode + Interlock Kelembapan!
#define DEFAULT_MIST_TEMP_ON      30.0f
#define DEFAULT_MIST_TEMP_OFF     28.5f
#define DEFAULT_MIST_MAX_RH       75.0f // BLOKIR misting jika RH >= 75% (cegah efek sauna!)
#define DEFAULT_MIST_ON_SEC       12    // Durasi semprot (detik)
#define DEFAULT_MIST_COOLDOWN_SEC 180   // Jeda penguapan (detik)

// Pompa Pengisi Air Minum (Relay 3) — Hysteresis + Anti-Dry-Run Timeout
#define DEFAULT_WATER_LOW_PCT     25.0f
#define DEFAULT_WATER_HIGH_PCT    85.0f
#define DEFAULT_PUMP_MAX_RUN_SEC  60

// Lampu Fotoperiod Ayam Petelur (Relay 4) — Total Cahaya ~15.5 Jam (05:00 - 20:30)
#define DEFAULT_LIGHT_MORN_START  300   // 05:00
#define DEFAULT_LIGHT_MORN_END    390   // 06:30
#define DEFAULT_LIGHT_EVE_START   1050  // 17:30
#define DEFAULT_LIGHT_EVE_END     1230  // 20:30

// ============================================================================
// 7. INTERVAL WAKTU SISTEM (NON-BLOCKING)
// ============================================================================
#define SENSOR_INTERVAL_MS        3000UL  // Baca semua sensor tiap 3 detik
#define UART_HEARTBEAT_MS         5000UL  // Heartbeat/sync ke Arduino tiap 5 detik
#define TELEMETRY_INTERVAL_MS     20000UL // Kirim data ke banuamanu.id tiap 20 detik
#define WIFI_RETRY_INTERVAL_MS    30000UL // Coba sambung ulang Wi-Fi rumah tiap 30 detik
#define ESP_WDT_TIMEOUT_SEC       30      // Hardware Watchdog ESP32 (30 detik)

#endif // CONFIG_H
