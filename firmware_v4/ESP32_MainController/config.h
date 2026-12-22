#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================================
// [0] SAKELAR 1 BARIS ON/OFF SERIAL MONITOR (BERLAKU UNTUK SELURUH PROGRAM!)
// ============================================================================
//   ON  (Aktif) : #define ENABLE_SERIAL_DEBUG      <-- Hapus "//" untuk ON
//   OFF (Mati)  : // #define ENABLE_SERIAL_DEBUG   <-- Beri  "//" untuk OFF
// Saat OFF, seluruh Serial.begin, Serial.print, & CLI dihapus total oleh compiler!
// ============================================================================
// #define ENABLE_SERIAL_DEBUG   // <-- UBAH HANYA BARIS INI: beri "//" untuk OFF!

#define SERIAL_AUTO_PRINT_MS  5000UL  // Interval tampilan otomatis saat Serial ON

#ifdef ENABLE_SERIAL_DEBUG
  #define DBG_BEGIN(baud)     Serial.begin(baud)
  #define DBG_PRINT(x)        Serial.print(x)
  #define DBG_PRINT_F(x, d)   Serial.print(x, d)
  #define DBG_PRINTLN(x)      Serial.println(x)
  #define DBG_PRINTF(...)     Serial.printf(__VA_ARGS__)
#else
  #define DBG_BEGIN(baud)     ((void)0)
  #define DBG_PRINT(x)        ((void)0)
  #define DBG_PRINT_F(x, d)   ((void)0)
  #define DBG_PRINTLN(x)      ((void)0)
  #define DBG_PRINTF(...)     ((void)0)
#endif

// Muat kredensial lokal rahasia dari secrets.h jika tersedia
#ifdef __has_include
  #if __has_include("secrets.h")
    #include "secrets.h"
  #endif
#endif

// ============================================================================
// 1. IDENTITAS PERANGKAT & DEFAULT WEBSITE API (SEMUA BISA DIUBAH DI LOCALHOST!)
// ============================================================================
#define FIRMWARE_VERSION        "4.1.0-banuamanu-rtos"
#ifndef DEVICE_ID
  #define DEVICE_ID             "BM-COOP-001"
#endif
#ifndef DEVICE_API_KEY
  #define DEVICE_API_KEY        "GANTI_DENGAN_API_KEY_BANUAMANU"
#endif

// Default Endpoint API milik website https://www.banuamanu.id/ (bisa diubah di Web HP!)
#define DEFAULT_API_URL         "https://www.banuamanu.id/api/v1/telemetry"
#define DEFAULT_CLOUD_ENABLED   false
#define DEFAULT_TELEMETRY_SEC   20      // Interval kirim HTTPS (detik)
#define HTTPS_SKIP_CERT_VERIFY  true    // Ubah false & isi Root CA saat produksi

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
// 2. ON-DEMAND LOCALHOST HOTSPOT + SMART TIMER (60 DETIK IDLE AUTO-OFF!)
// ============================================================================
#define LOCAL_AP_SSID           "BanuaManu-Coop-001"
#ifndef LOCAL_AP_PASSWORD
  #define LOCAL_AP_PASSWORD     "banuamanu123"
#endif
#define MDNS_HOSTNAME           "banuamanu"

// false = Localhost/Hotspot MATI saat boot, HANYA menyala saat Push Button D14 ditekan!
#define AP_START_ON_BOOT        false

// Smart Timer v4.1: menyala 60 dtk setelah tombol D14 ditekan; otomatis reset
// ke 60 dtk selama pengguna aktif berinteraksi di Web HP (batas keras 15 mnt),
// dan mati otomatis 60 dtk setelah tidak ada aktivitas / HP keluar!
#define DEFAULT_AP_DURATION_SEC 60      // 1 MENIT (bisa diubah 30 - 600 dtk)
#define AP_MAX_HARD_CAP_SEC     900     // Batas keras maksimal 15 menit per sesi

#ifndef DEFAULT_STA_SSID
  #define DEFAULT_STA_SSID      ""
#endif
#ifndef DEFAULT_STA_PASS
  #define DEFAULT_STA_PASS      ""
#endif

// Zona Waktu Indonesia (WIB=7, WITA=8, WIT=9 -> bisa diubah langsung di Localhost HP!)
#define NTP_SERVER_1            "pool.ntp.org"
#define NTP_SERVER_2            "time.google.com"
#define DEFAULT_GMT_OFFSET_HR   8       // Default WITA (+8)

// ============================================================================
// 3. PETA PIN FIX (TIDAK MENGUBAH 1 PUN PIN YANG SUDAH TERPASANG DI Esp32_1!)
//    + PIN KOSONG AMAN UNTUK LED INDIKATOR & PERINGATAN (D23)
// ============================================================================
// 4x Sensor Suhu & Kelembapan DHT22/V182 (FIX)
#define PIN_DHT_ZONA1           33      // D33 : Zona 1 - Kiri / Inlet
#define PIN_DHT_ZONA2           18      // D18 : Zona 2 - Tengah / Area Ayam
#define PIN_DHT_ZONA3           19      // D19 : Zona 3 - Kanan / Exhaust
#define PIN_DHT_ZONA4           21      // D21 : Zona 4 - Atas / Pembanding Luar
#define DHT1_TYPE               DHT22
#define DHT2_TYPE               DHT22
#define DHT3_TYPE               DHT22
#define DHT4_TYPE               DHT22

// 1x Sensor Suhu Waterproof DS18B20 (FIX)
#define PIN_DS18_WATERPROOF     4       // D4  : Pull-Up 4.7kOhm dicabang ke +3.3V

// 1x Sensor Gas MQ (FIX)
#define PIN_GAS_AO              32      // D32 : ADC1_CH4 (Divider 1k/2k)

// 1x Sensor Jarak Ultrasonik Air Minum (FIX)
#define PIN_US_TRIG             25      // D25 : Trigger
#define PIN_US_ECHO             26      // D26 : Echo (Divider 1k/2k jika 5V)

// Float Switch & Push Button Localhost (FIX)
#define PIN_FLOAT_FULL          27      // D27 : INPUT_PULLUP -> GND (LOW = PENUH)
#define PIN_BTN_LOCALHOST       14      // D14 : Push Button (singkat = AP ON 60s, tahan 5s = Reset WiFi)

// LED Indikator Localhost & Peringatan Sensor (D23 -> Resistor 220-330 Ohm -> LED -> GND)
#define PIN_LED_STATUS          23      // D23 : Pin kosong aman & non-strapping!
#define LED_ACTIVE_HIGH         true

// Komunikasi Serial UART2 ke Arduino Uno (FIX sesuai Esp32_1.ino & ArduinoUno.ino!)
#define USE_ARDUINO_SLAVE       true
// false = Kirim "R1:1"/"R1:0".."R4:1"/"R4:0" via Non-Blocking TX Queue (25 ms)
// true  = Kirim "SET:a,b,c,d" (khusus Arduino_RelayController / SafetyUno)
#define UART_USE_ATOMIC_PROTOCOL false
#define PIN_UART_RX2            17      // FIX sesuai Esp32_1.ino (RX2=17)
#define PIN_UART_TX2            16      // FIX sesuai Esp32_1.ino (TX2=16)
#define UART_BAUDRATE           9600
#define UART_TX_SPACING_MS      25UL    // Jeda non-blocking antar perintah R1..R4

// Cadangan jika suatu saat ganti mode Single-ESP32 (USE_ARDUINO_SLAVE = false)
#define DIRECT_RELAY1_PIN       22
#define DIRECT_RELAY2_PIN       13
#define DIRECT_RELAY3_PIN       16
#define DIRECT_RELAY4_PIN       17
#define DIRECT_RELAY_ACTIVE_LOW true

// ============================================================================
// 4. KONFIGURASI FREERTOS DUAL-CORE (ZERO-LAG ARCHITECTURE v4.1)
// ============================================================================
#define RTOS_WEB_CORE           0       // Core 0: Wi-Fi Driver + Local WebServer + DNS
#define RTOS_CLOUD_CORE         0       // Core 0: HTTPS Client (terpisah, tak blokir Core 1!)
#define RTOS_CTRL_CORE          1       // Core 1: Sensor Staggered + Otomatisasi + Failsafe + UART
#define RTOS_WEB_STACK_BYTES    6144
#define RTOS_CLOUD_STACK_BYTES  10240
#define RTOS_WEB_PRIORITY       1
#define RTOS_CLOUD_PRIORITY     1
#define RTOS_CTRL_PRIORITY      2

// ============================================================================
// 5. NILAI PABRIK (FACTORY DEFAULTS) — 42 VARIABEL DINAMIS DI LOCALHOST HP!
// ============================================================================
// Grup 1: Tangki Air Minum & Ultrasonik
#define DEFAULT_TANK_FULL_CM      25.0f
#define DEFAULT_TANK_EMPTY_CM     55.0f
#define DEFAULT_US_MIN_VALID_CM   10.0f // Sesuai penyesuaian Esp32_1!
#define US_MAX_VALID_CM           200.0f
#define DEFAULT_WATER_LOW_PCT     25.0f
#define DEFAULT_WATER_HIGH_PCT    85.0f
#define DEFAULT_PUMP_MAX_RUN_SEC  60
#define DEFAULT_PUMP_DRYRUN_SEC   25
#define DEFAULT_PUMP_MAX_PER_HR   6     // Failsafe anti-bocor pipa: maks 6 siklus isi/jam
#define DEFAULT_USE_FLOAT_SWITCH  false
#define DEFAULT_US_ENABLED        true  // Set false lewat HP jika ultrasonik belum dipasang

// Grup 2: Kontrol Kipas Exhaust (R2) - Hysteresis
#define DEFAULT_FAN_TEMP_ON       28.0f
#define DEFAULT_FAN_TEMP_OFF      26.5f
#define DEFAULT_FAN_THI_ON        72.0f
#define DEFAULT_FAN_THI_OFF       70.0f
#define DEFAULT_FAN_RH_ON         80.0f
#define DEFAULT_FAN_RH_OFF        74.0f

// Grup 3: Kontrol Penyemprot Embun / Misting (R1) - Pulse + RH Interlock
#define DEFAULT_MIST_TEMP_ON      30.0f
#define DEFAULT_MIST_TEMP_OFF     28.5f
#define DEFAULT_MIST_MAX_RH       75.0f
#define DEFAULT_MIST_ON_SEC       12
#define DEFAULT_MIST_COOLDOWN_SEC 180

// Grup 4: Sensor Gas MQ
#define GAS_PREHEAT_MS            60000UL
#define DEFAULT_GAS_ENABLED       true  // Set false lewat HP jika sensor gas belum dipasang
#define DEFAULT_GAS_WARN_ADC      1500
#define DEFAULT_GAS_DANGER_ADC    2500
#define DEFAULT_GAS_SAFE_ADC      1200

// Grup 5: Kalibrasi Offset & Peran Sensor Suhu
#define DEFAULT_DHT_TEMP_OFFSET   0.0f
#define DEFAULT_DHT_HUM_OFFSET    0.0f
#define DEFAULT_DHT4_INSIDE_COOP  true
#define DEFAULT_DS18_IN_COOP_AVG  false
#define DEFAULT_WATER_TEMP_WARN_C 27.0f

// Grup 6: Jadwal Lampu Fotoperiod (R4)
#define DEFAULT_LIGHT_ENABLED     true
#define DEFAULT_LIGHT_MORN_START  300   // 05:00
#define DEFAULT_LIGHT_MORN_END    390   // 06:30
#define DEFAULT_LIGHT_EVE_START   1050  // 17:30
#define DEFAULT_LIGHT_EVE_END     1230  // 20:30

// Grup 7: Flexible Relay Channel Mapping (1..4, wajib unik!)
#define DEFAULT_CH_MIST           1     // Default R1
#define DEFAULT_CH_FAN            2     // Default R2
#define DEFAULT_CH_WATER          3     // Default R3
#define DEFAULT_CH_LIGHT          4     // Default R4

// Grup 8: Timing Staggered Non-Blocking & Failsafe Profesional
#define DEFAULT_MANUAL_TIMEOUT_MIN 30      // Auto-fallback MANUAL -> AUTO (30 mnt)
#define MIN_RELAY_HOLD_MS          10000UL // Anti-chatter: tahan min 10 dtk
#define MAX_TEMP_JUMP_PER_CYCLE_C  8.0f    // Slew-rate filter: tolak glitch >8C
#define DHT_STEP_INTERVAL_MS       600UL   // Baca 1 DHT setiap 600ms (4 DHT = 2.4 dtk, anti-lag!)
#define DS18_CYCLE_INTERVAL_MS     3000UL  // Siklus DS18B20 non-blocking tiap 3 dtk
#define GAS_INTERVAL_MS            1000UL  // Sampling Gas MQ tiap 1 dtk (1.4 ms)
#define US_PING_STEP_MS            65UL    // 1 ping ultrasonik setiap 65 ms (0 delay!)
#define US_BURST_REST_MS           2000UL  // Jeda antar 7-sampel median ultrasonik
#define CONTROL_EVAL_INTERVAL_MS   500UL   // Evaluasi otomatisasi & failsafe tiap 500 ms
#define UART_HEARTBEAT_MS          5000UL  // Heartbeat ke Arduino Uno tiap 5 dtk
#define WIFI_RETRY_INTERVAL_MS     30000UL
#define ESP_WDT_TIMEOUT_SEC        30

#endif // CONFIG_H
