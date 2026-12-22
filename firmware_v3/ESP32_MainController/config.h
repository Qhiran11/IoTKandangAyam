#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================================
// [0] SAKELAR 1 BARIS ON/OFF SERIAL MONITOR (UNTUK KESELURUHAN PROGRAM!)
// ============================================================================
//   ON  (Aktif) : #define ENABLE_SERIAL_DEBUG      <-- Hapus "//" untuk ON
//   OFF (Mati)  : // #define ENABLE_SERIAL_DEBUG   <-- Beri  "//" untuk OFF
//
// Saat OFF, seluruh Serial.begin, Serial.print, & CLI dihapus total oleh
// compiler (0 beban CPU, 0 RAM string, 0 delay UART USB!).
// ============================================================================
#define ENABLE_SERIAL_DEBUG   // <-- UBAH HANYA BARIS INI: beri "//" untuk OFF!

// Interval tampilan otomatis monitoring di Serial Monitor (saat ON)
#define SERIAL_AUTO_PRINT_MS  5000UL

// Makro Debug Nol-Beban (jangan ubah bagian ini)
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

// Muat kredensial rahasia lokal dari secrets.h jika file tersedia
#ifdef __has_include
  #if __has_include("secrets.h")
    #include "secrets.h"
  #endif
#endif

// ============================================================================
// 1. IDENTITAS PERANGKAT & SERVER WEBSITE BANUAMANU.ID (FIRMWARE v3.0)
// ============================================================================
#define FIRMWARE_VERSION    "3.0.0-banuamanu"
#ifndef DEVICE_ID
  #define DEVICE_ID         "BM-COOP-001"
#endif
#ifndef DEVICE_API_KEY
  #define DEVICE_API_KEY    "GANTI_DENGAN_API_KEY_BANUAMANU"
#endif

#define API_TELEMETRY_URL   "https://www.banuamanu.id/api/v1/telemetry"
#define DEFAULT_CLOUD_ENABLED  false   // Bisa diaktifkan kapan saja lewat Web HP
#define HTTPS_SKIP_CERT_VERIFY true    // Ubah false & isi Root CA saat produksi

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
// 2. SMART TIMED HOTSPOT AP (HEMAT DAYA & TIDAK MEMBEBANI ESP32 TERUS-MENERUS!)
// ============================================================================
#define LOCAL_AP_SSID          "BanuaManu-Coop-001"
#ifndef LOCAL_AP_PASSWORD
  #define LOCAL_AP_PASSWORD    "banuamanu123"
#endif
#define MDNS_HOSTNAME          "banuamanu"   // http://banuamanu.local saat di Wi-Fi rumah

// Rentang waktu Hotspot AP menyala (otomatis MATI setelah habis agar ESP32 ringan & dingin!)
// Cara menyalakan lagi kapan saja: tekan singkat tombol D14 (1 dtk), ketik AP_ON, atau restart.
#define AP_INITIAL_TIMEOUT_SEC     300UL  // 5 menit menyala saat boot / setelah dinyalakan manual
#define AP_CLIENT_GRACE_SEC         60UL  // Jika HP selesai & putus, matikan AP setelah 60 detik idle
#define AP_MAX_SESSION_SEC        1800UL  // Batas keras maksimal 30 menit nonstop (cegah lupa tutup HP)
#define STA_FAIL_WAKE_AP_SEC       300UL  // Jika Wi-Fi rumah putus >5 mnt, bangunkan AP sekali (5 mnt)
#define STA_FAIL_WAKE_COOLDOWN_SEC 1800UL // Jeda minimal 30 menit sebelum auto-wake AP berikutnya

#ifndef DEFAULT_STA_SSID
  #define DEFAULT_STA_SSID  ""
#endif
#ifndef DEFAULT_STA_PASS
  #define DEFAULT_STA_PASS  ""
#endif

// Zona Waktu Indonesia (WIB = 25200, WITA = 28800, WIT = 32400)
#define NTP_SERVER_1        "pool.ntp.org"
#define NTP_SERVER_2        "time.google.com"
#define GMT_OFFSET_SEC      28800 // Default WITA (+8). Ubah 25200 untuk WIB (+7)
#define DAYLIGHT_OFFSET_SEC 0

// ============================================================================
// 3. MODE ARSITEKTUR KONTROLER RELAY & PROTOKOL UART
// ============================================================================
// true  = Dual-Controller (ESP32 -> UART2 -> Arduino Mega/Uno Relay Controller)
// false = Single-Controller (ESP32 mengendalikan relay langsung di D23,D22,D16,D17)
#define USE_ARDUINO_SLAVE          true

// false = Protokol "R1:1"/"R1:0".."R4:1"/"R4:0" -> 100% KOMPATIBEL ArduinoUno.ino & Arduino_RelayController.ino!
// true  = Protokol Atomic ("SET:a,b,c,d") -> khusus jika sudah upload Arduino_RelayController.ino
#define UART_USE_ATOMIC_PROTOCOL   false

#define DIRECT_RELAY1_PIN   23    // Pompa Embun/Mist (jika USE_ARDUINO_SLAVE = false)
#define DIRECT_RELAY2_PIN   22    // Kipas Exhaust
#define DIRECT_RELAY3_PIN   16    // Pompa Air Minum
#define DIRECT_RELAY4_PIN   17    // Lampu Fotoperiod
#define DIRECT_RELAY_ACTIVE_LOW true

// ============================================================================
// 4. PETA PIN TERVERIFIKASI — PATOKAN DARI FOLDER Esp32_1 (HASIL TESTING!)
// ============================================================================
// 4x Sensor Suhu & Kelembapan DHT (Patokan: Esp32_1/Test_4x_DHT.ino)
// Seluruh modul V182 biru sudah terverifikasi menggunakan protokol 16-bit DHT22!
#define PIN_DHT_ZONA1       33    // D33 : Zona 1 - Kiri / Inlet
#define PIN_DHT_ZONA2       18    // D18 : Zona 2 - Tengah / Area Ayam
#define PIN_DHT_ZONA3       19    // D19 : Zona 3 - Kanan / Exhaust
#define PIN_DHT_ZONA4       21    // D21 : Zona 4 - Atas / Pembanding Luar

#define DHT1_TYPE           DHT22 // Sesuai hasil uji Esp32_1/Test_4x_DHT.ino
#define DHT2_TYPE           DHT22
#define DHT3_TYPE           DHT22
#define DHT4_TYPE           DHT22
#define DHT4_INSIDE_COOP    true  // false jika Zona 4 dipasang di luar kandang

// 1x Sensor Suhu Waterproof DS18B20 (Patokan: Esp32_1/SensorSuhuWaterProff.ino)
#define PIN_DS18_WATERPROOF 4     // D4  : Pull-Up 4.7kOhm dicabang ke +3.3V
#define DS18_INCLUDE_IN_COOP_AVG false // false = di tangki air minum; true = ikut rata-rata udara

// Sensor Gas Amonia / MQ-135 (Patokan: Esp32_1/sensor_gas.ino)
#define PIN_GAS_AO          32    // D32 : ADC1_CH4 (aman saat Wi-Fi ON, Divider 1k/2k)

// Sensor Jarak Ultrasonik Air Minum (Patokan: Esp32_1/Test_Ultrasonic_AirMinum.ino)
#define PIN_US_TRIG         25    // D25 : Output Trigger
#define PIN_US_ECHO         26    // D26 : Input Echo (Divider 1k/2k jika 5V)

// Float Switch & Tombol Multi-Fungsi (Patokan: Esp32_1/Test_FloatSwitch_dan_TombolReset.ino)
// Tombol D14: Tekan singkat (0.3-3 dtk) = Nyalakan Hotspot AP 5 mnt | Tahan >=5 dtk = Reset Wi-Fi STA!
#define USE_FLOAT_SWITCH    false // Ubah true jika Float Switch terpasang di D27
#define PIN_FLOAT_FULL      27    // D27 : INPUT_PULLUP -> GND saat tangki penuh (LOW = PENUH)
#define PIN_BTN_AP_RESET    14    // D14 : INPUT_PULLUP -> GND (Short=AP ON, Long 5s=Reset WiFi)

// Komunikasi Serial UART2 ke Arduino (Patokan fisik & uji: Esp32_1/Esp32_1.ino!)
#define PIN_UART_RX2        17    // Sesuai penyesuaian fisik Anda di Esp32_1.ino (RX2=17)
#define PIN_UART_TX2        16    // Sesuai penyesuaian fisik Anda di Esp32_1.ino (TX2=16)
#define UART_BAUDRATE       9600

// ============================================================================
// 5. KALIBRASI TANGKI ULTRASONIK (PATOKAN: Esp32_1/Test_Ultrasonic_AirMinum.ino)
// ============================================================================
#define DEFAULT_TANK_FULL_CM    25.0f // Jarak (cm) saat air PENUH (100%)
#define DEFAULT_TANK_EMPTY_CM   55.0f // Jarak (cm) saat air KOSONG (0%)
#define US_MIN_VALID_CM         10.0f // Diubah dari 15.0f -> 10.0f sesuai hasil uji Esp32_1!
#define US_MAX_VALID_CM         200.0f

// ============================================================================
// 6. AMBANG BATAS DEFAULT AYAM PETELUR (IKLIM TROPIS INDONESIA)
// ============================================================================
// Kipas Exhaust (Relay 2) - Hysteresis
#define DEFAULT_FAN_TEMP_ON       28.0f
#define DEFAULT_FAN_TEMP_OFF      26.5f
#define DEFAULT_FAN_THI_ON        72.0f
#define DEFAULT_FAN_THI_OFF       70.0f
#define DEFAULT_FAN_RH_ON         80.0f
#define DEFAULT_FAN_RH_OFF        74.0f

// Sensor Gas MQ (Patokan threshold: Esp32_1/sensor_gas.ino -> 1500 / 2500)
#define GAS_PREHEAT_MS            60000UL // 60 detik preheating setelah nyala
#define DEFAULT_GAS_WARN_ADC      1500
#define DEFAULT_GAS_DANGER_ADC    2500
#define DEFAULT_GAS_SAFE_ADC      1200

// Penyemprot Embun / Misting (Relay 1) - Pulse Mode + RH Interlock
#define DEFAULT_MIST_TEMP_ON      30.0f
#define DEFAULT_MIST_TEMP_OFF     28.5f
#define DEFAULT_MIST_MAX_RH       75.0f // Blokir misting jika RH >= 75% (cegah efek sauna)
#define DEFAULT_MIST_ON_SEC       12
#define DEFAULT_MIST_COOLDOWN_SEC 180

// Pompa Pengisi Air Minum (Relay 3) - Hysteresis + Anti-Dry-Run
#define DEFAULT_WATER_LOW_PCT     25.0f
#define DEFAULT_WATER_HIGH_PCT    85.0f
#define DEFAULT_PUMP_MAX_RUN_SEC  60

// Lampu Fotoperiod Ayam Petelur (Relay 4) - Total Cahaya ~15.5 Jam (05:00 - 20:30)
#define DEFAULT_LIGHT_MORN_START  300   // 05:00
#define DEFAULT_LIGHT_MORN_END    390   // 06:30
#define DEFAULT_LIGHT_EVE_START   1050  // 17:30
#define DEFAULT_LIGHT_EVE_END     1230  // 20:30

// ============================================================================
// 7. INTERVAL WAKTU SISTEM (NON-BLOCKING)
// ============================================================================
#define SENSOR_INTERVAL_MS        3000UL  // Baca sensor tiap 3 detik
#define UART_HEARTBEAT_MS         5000UL  // Heartbeat/sync ke Arduino tiap 5 detik
#define TELEMETRY_INTERVAL_MS     20000UL // Kirim ke banuamanu.id tiap 20 detik
#define WIFI_RETRY_INTERVAL_MS    30000UL // Reconnect Wi-Fi rumah tiap 30 detik
#define ESP_WDT_TIMEOUT_SEC       30      // Hardware Task Watchdog (30 detik)

#endif // CONFIG_H
