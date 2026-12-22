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
#define FIRMWARE_VERSION        "5.0.0-banuamanu-rtos"
#ifndef DEVICE_ID
  #define DEVICE_ID             "BM-COOP-001"
#endif
#ifndef DEVICE_API_KEY
  #define DEVICE_API_KEY        "GANTI_DENGAN_API_KEY_BANUAMANU"
#endif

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
// 2. SMART LOCALHOST HOTSPOT + AUTO-RETURN KE MODE AUTO SAAT PUTUS!
// ============================================================================
#define LOCAL_AP_SSID             "BanuaManu-Coop-001"
#ifndef LOCAL_AP_PASSWORD
  #define LOCAL_AP_PASSWORD       "banuamanu123"
#endif
#define MDNS_HOSTNAME             "banuamanu"

#define AP_START_ON_BOOT          false  // Mati saat boot -> tekan Push Button D14 untuk ON
#define DEFAULT_AP_DURATION_SEC   60     // Smart Timer 60 dtk (reset tiap interaksi di Web HP)
#define AP_MAX_HARD_CAP_SEC       900    // Batas keras maksimal 15 menit per sesi
#define AP_CLIENT_LOST_REVERT_MS  5000UL // Jika HP putus >5 dtk -> otomatis balik ke MODE AUTO!

#ifndef DEFAULT_STA_SSID
  #define DEFAULT_STA_SSID        ""
#endif
#ifndef DEFAULT_STA_PASS
  #define DEFAULT_STA_PASS        ""
#endif

// Zona Waktu Indonesia (WIB=7, WITA=8, WIT=9 -> bisa diubah langsung di Localhost HP!)
#define NTP_SERVER_1              "pool.ntp.org"
#define NTP_SERVER_2              "time.google.com"
#define DEFAULT_GMT_OFFSET_HR     8      // Default WITA (+8)

// ============================================================================
// 3. PETA PIN FIX v5.0 (TIDAK MENGUBAH PIN FIX Esp32_1; SENSOR GAS D32 DIHAPUS!)
// ============================================================================
// 4x Sensor Suhu & Kelembapan DHT22/V182 (FIX)
#define PIN_DHT_ZONA1             33     // D33 : Sensor Suhu 1 (Zona Kiri / Inlet)
#define PIN_DHT_ZONA2             18     // D18 : Sensor Suhu 2 (Zona Tengah / Area Ayam)
#define PIN_DHT_ZONA3             19     // D19 : Sensor Suhu 3 (Zona Kanan / Exhaust)
#define PIN_DHT_ZONA4             21     // D21 : Sensor Suhu 4 (Zona Atas / Pembanding Luar)
#define DHT1_TYPE                 DHT22
#define DHT2_TYPE                 DHT22
#define DHT3_TYPE                 DHT22
#define DHT4_TYPE                 DHT22

// 1x Sensor Suhu 5 Waterproof DS18B20 (FIX)
#define PIN_DS18_WATERPROOF       4      // D4  : Pull-Up 4.7kOhm dicabang ke +3.3V

// [v5.0] Sensor Gas MQ dihapus -> Pin D32 kini KOSONG AMAN (cadangan ADC1)!

// 1x Sensor Jarak Ultrasonik Air Minum (FIX)
#define PIN_US_TRIG               25     // D25 : Trigger
#define PIN_US_ECHO               26     // D26 : Echo (Divider 1k/2k jika 5V)

// Float Switch & Push Button Localhost (FIX)
#define PIN_FLOAT_FULL            27     // D27 : INPUT_PULLUP -> GND (LOW = PENUH)
#define PIN_BTN_LOCALHOST         14     // D14 : Push Button (singkat = AP ON 60s, tahan 5s = Reset WiFi)

// LED Indikator Localhost & Peringatan Sensor (D23 -> Resistor 220-330 Ohm -> LED -> GND)
#define PIN_LED_STATUS            23     // D23 : Pin kosong aman & non-strapping
#define LED_ACTIVE_HIGH           true

// Komunikasi Serial UART2 ke Arduino Uno (FIX sesuai Esp32_1.ino & ArduinoUno.ino!)
#define USE_ARDUINO_SLAVE         true
#define UART_USE_ATOMIC_PROTOCOL  false  // R1:1/R1:0..R4:1/R4:0 (100% cocok ArduinoUno.ino!)
#define PIN_UART_RX2              17     // FIX sesuai Esp32_1.ino (RX2=17)
#define PIN_UART_TX2              16     // FIX sesuai Esp32_1.ino (TX2=16)
#define UART_BAUDRATE             9600
#define UART_TX_SPACING_MS        40UL   // Jeda non-blocking 40 ms antar perintah R1..R4 (anti-drop!)

// Cadangan jika suatu saat ganti mode Single-ESP32 (USE_ARDUINO_SLAVE = false)
#define DIRECT_RELAY1_PIN         22
#define DIRECT_RELAY2_PIN         13
#define DIRECT_RELAY3_PIN         16
#define DIRECT_RELAY4_PIN         17
#define DIRECT_RELAY_ACTIVE_LOW   true

// ============================================================================
// 4. KONFIGURASI FREERTOS DUAL-CORE (ZERO-LAG ARCHITECTURE v5.0)
// ============================================================================
#define RTOS_WEB_CORE             0      // Core 0: Wi-Fi Driver + Local WebServer + DNS
#define RTOS_CLOUD_CORE           0      // Core 0: HTTPS Client (jeda otomatis saat AP aktif!)
#define RTOS_CTRL_CORE            1      // Core 1: Sensor Staggered + Otomatisasi + Failsafe + UART
#define RTOS_WEB_STACK_BYTES      6144
#define RTOS_CLOUD_STACK_BYTES    10240
#define RTOS_WEB_PRIORITY         1
#define RTOS_CLOUD_PRIORITY       1
#define RTOS_CTRL_PRIORITY        2

// ============================================================================
// 5. NILAI PABRIK (FACTORY DEFAULTS) — TEPAT 48 VARIABEL DINAMIS DI LOCALHOST HP!
// ============================================================================
// Grup 1 (10): Tangki Air Minum & Ultrasonik
#define DEFAULT_TANK_FULL_CM      25.0f
#define DEFAULT_TANK_EMPTY_CM     55.0f
#define DEFAULT_US_MIN_VALID_CM   10.0f
#define US_MAX_VALID_CM           200.0f
#define DEFAULT_WATER_LOW_PCT     25.0f
#define DEFAULT_WATER_HIGH_PCT    85.0f
#define DEFAULT_PUMP_MAX_RUN_SEC  60
#define DEFAULT_PUMP_DRYRUN_SEC   25
#define DEFAULT_PUMP_MAX_PER_HR   6
#define DEFAULT_USE_FLOAT_SWITCH  false
#define DEFAULT_US_ENABLED        true

// Grup 2 (6): Kontrol Kipas Exhaust - Hysteresis
#define DEFAULT_FAN_TEMP_ON       28.0f
#define DEFAULT_FAN_TEMP_OFF      26.5f
#define DEFAULT_FAN_THI_ON        72.0f
#define DEFAULT_FAN_THI_OFF       70.0f
#define DEFAULT_FAN_RH_ON         80.0f
#define DEFAULT_FAN_RH_OFF        74.0f

// Grup 3 (5): Kontrol Penyemprot Embun / Misting - Pulse + RH Interlock
#define DEFAULT_MIST_TEMP_ON      30.0f
#define DEFAULT_MIST_TEMP_OFF     28.5f
#define DEFAULT_MIST_MAX_RH       75.0f
#define DEFAULT_MIST_ON_SEC       12
#define DEFAULT_MIST_COOLDOWN_SEC 180

// Grup 4 (5): Kalibrasi Offset & Peran Sensor Suhu
#define DEFAULT_DHT_TEMP_OFFSET   0.0f
#define DEFAULT_DHT_HUM_OFFSET    0.0f
#define DEFAULT_DHT4_INSIDE_COOP  true
#define DEFAULT_DS18_IN_COOP_AVG  false
#define DEFAULT_WATER_TEMP_WARN_C 27.0f

// Grup 5 (4): Jadwal Lampu 100% Berbasis WAKTU (18:00 - 22:00, sisanya MATI!)
#define DEFAULT_LIGHT_ENABLED     true
#define DEFAULT_LIGHT_START_MIN   1080   // 18:00 (18 * 60)
#define DEFAULT_LIGHT_END_MIN     1320   // 22:00 (22 * 60)

// Grup 6 (9): Flexible Relay Channel Mapping (1..4) + Polaritas Invert + Interlock
#define DEFAULT_CH_MIST           1      // Default R1 (Pin 7 Uno)
#define DEFAULT_CH_FAN            2      // Default R2 (Pin 6 Uno)
#define DEFAULT_CH_WATER          3      // Default R3 (Pin 5 Uno)
#define DEFAULT_CH_LIGHT          4      // Default R4 (Pin 4 Uno)
#define DEFAULT_INV_R1            false  // Set true di HP jika R1 fisik bekerja terbalik!
#define DEFAULT_INV_R2            false  // Set true di HP jika R2 fisik bekerja terbalik!
#define DEFAULT_INV_R3            false  // Set true di HP jika R3 fisik bekerja terbalik!
#define DEFAULT_INV_R4            false  // Set true di HP jika R4 fisik bekerja terbalik!
#define DEFAULT_PUMP_INTERLOCK    true   // Cegah Pompa Mist & Pompa Air nyala bersamaan

// Grup 7 (9): Timing, Manual Auto-Fallback, Smart AP & Cloud Website
#define DEFAULT_MANUAL_TIMEOUT_MIN 30
#define MIN_RELAY_HOLD_MS          10000UL
#define MAX_TEMP_JUMP_PER_CYCLE_C  8.0f
#define DHT_STEP_INTERVAL_MS       600UL
#define DS18_CYCLE_INTERVAL_MS     3000UL
#define US_PING_STEP_MS            65UL
#define US_BURST_REST_MS           2000UL
#define CONTROL_EVAL_INTERVAL_MS   500UL
#define UART_HEARTBEAT_MS          5000UL
#define WIFI_RETRY_INTERVAL_MS     30000UL
#define ESP_WDT_TIMEOUT_SEC        30

#endif // CONFIG_H
