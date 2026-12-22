/*
 * ============================================================================
 * BANUAMANU SMART LAYER COOP — ESP32 MAIN CONTROLLER (REVISI v2.1)
 * ============================================================================
 * Arsitektur : Offline-First Edge Automation + Local Mobile Web Dashboard
 *              (http://192.168.4.1) + HTTPS Telemetry ke banuamanu.id
 * Sensor     : 4x DHT11 (D33, D18, D19, D21) -> Suhu & Kelembapan 4 Zona
 *              1x DS18B20 Waterproof (D4 + Pull-Up 4.7kΩ) -> Suhu Air Minum
 *              1x Sensor Gas MQ-135 / MQ-137 (D32 ADC1 via Voltage Divider 1k/2k)
 *              1x Ultrasonik JSN-SR04T / HC-SR04 (D25 TRIG, D26 ECHO + Divider)
 *              1x Float Switch Anti-Banjir Opsional (D27)
 * Aktuator   : Via UART2 (RX2=D16, TX2=D17) ke Arduino Mega/Uno Relay Safety Controller
 *              R1 = Pompa Embun/Mist | R2 = Kipas Exhaust | R3 = Pompa Minum | R4 = Lampu Fotoperiod
 *
 * Struktur Modular Sketch (digabung otomatis oleh Arduino IDE / arduino-cli):
 *   - ESP32_MainController.ino : Header, struct, global, prototipe, setup(), loop()
 *   - config.h / secrets.h     : Peta pin v2.1, ambang batas, & kredensial lokal
 *   - web_ui.h                 : Halaman HTML/CSS/JS Dashboard HP lokal (PROGMEM)
 *   - 01_system_storage.ino    : Hardware Watchdog (WDT) & penyimpanan NVS (Preferences)
 *   - 02_wifi_time.ino         : Wi-Fi Dual Mode (AP 192.168.4.1 + STA), DNS, mDNS & NTP
 *   - 03_sensors.ino           : Akuisisi 4x DHT11, 1x DS18B20, Gas MQ, Ultrasonik & THI
 *   - 04_automation.ino        : Mesin otomatisasi ayam petelur & safety interlocks
 *   - 05_relays_uart.ino       : Eksekutor relay (Dual-MCU UART2 / Single-ESP32)
 *   - 06_telemetry_api.ino     : JSON Builder & HTTPS Telemetry + Config (banuamanu.id)
 *   - 07_cli_diagnostics.ino   : Diagnostik Serial Monitor & perintah CLI (STATUS/JSON)
 *   - 08_local_web_server.ino  : Endpoint Web Server Lokal Port 80 untuk Browser HP
 *
 * Prasyarat Library (Arduino IDE -> Library Manager — HANYA 4 LIBRARY EKSTERNAL!):
 *   1. OneWire (Paul Stoffregen)
 *   2. DallasTemperature (Miles Burton)
 *   3. DHT sensor library (Adafruit) + Adafruit Unified Sensor
 *   4. ArduinoJson (Benoit Blanchon — otomatis mendukung v6 maupun v7!)
 * ============================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <time.h>
#include <esp_task_wdt.h>

#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <ArduinoJson.h>

#include "config.h"
#include "web_ui.h"

// Kompatibilitas otomatis ArduinoJson v6 & v7
#if ARDUINOJSON_VERSION_MAJOR >= 7
  #define CREATE_JSON_OBJ(parent, key) ((parent)[key].to<JsonObject>())
  #define CREATE_JSON_ARR(parent, key) ((parent)[key].to<JsonArray>())
  #define ADD_JSON_OBJ(arr)            ((arr).add<JsonObject>())
#else
  #define CREATE_JSON_OBJ(parent, key) ((parent).createNestedObject(key))
  #define CREATE_JSON_ARR(parent, key) ((parent).createNestedArray(key))
  #define ADD_JSON_OBJ(arr)            ((arr).createNestedObject())
#endif

// ============================================================================
// OBJEK SENSOR, WEB SERVER LOKAL & STORAGE
// ============================================================================
DHT dht1(PIN_DHT_ZONA1, DHT1_TYPE);
DHT dht2(PIN_DHT_ZONA2, DHT2_TYPE);
DHT dht3(PIN_DHT_ZONA3, DHT3_TYPE);
DHT dht4(PIN_DHT_ZONA4, DHT4_TYPE);
DHT* dhtList[4] = { &dht1, &dht2, &dht3, &dht4 };
const uint8_t DHT_PINS[4] = { PIN_DHT_ZONA1, PIN_DHT_ZONA2, PIN_DHT_ZONA3, PIN_DHT_ZONA4 };

OneWire owWaterproof(PIN_DS18_WATERPROOF);
DallasTemperature dsWaterproof(&owWaterproof);

WebServer   webServer(80);
DNSServer   dnsServer;
Preferences prefs;

// ============================================================================
// STRUKTUR KONFIGURASI DINAMIS (DISIMPAN DI NVS FLASH)
// ============================================================================
struct CoopConfig {
  bool  autoMode         = true;
  bool  manualR1Mist     = false;
  bool  manualR2Fan      = false;
  bool  manualR3Water    = false;
  bool  manualR4Light    = false;

  bool  cloudEnabled     = DEFAULT_CLOUD_ENABLED;
  char  staSsid[64]      = DEFAULT_STA_SSID;
  char  staPass[64]      = DEFAULT_STA_PASS;
  char  deviceId[40]     = DEVICE_ID;
  char  apiKey[96]       = DEVICE_API_KEY;

  float fanTempOn        = DEFAULT_FAN_TEMP_ON;
  float fanTempOff       = DEFAULT_FAN_TEMP_OFF;
  float fanThiOn         = DEFAULT_FAN_THI_ON;
  float fanThiOff        = DEFAULT_FAN_THI_OFF;
  float fanRhOn          = DEFAULT_FAN_RH_ON;
  float fanRhOff         = DEFAULT_FAN_RH_OFF;

  int   gasWarnAdc       = DEFAULT_GAS_WARN_ADC;
  int   gasDangerAdc     = DEFAULT_GAS_DANGER_ADC;
  int   gasSafeAdc       = DEFAULT_GAS_SAFE_ADC;

  float mistTempOn       = DEFAULT_MIST_TEMP_ON;
  float mistTempOff      = DEFAULT_MIST_TEMP_OFF;
  float mistMaxRh        = DEFAULT_MIST_MAX_RH;
  uint16_t mistOnSec     = DEFAULT_MIST_ON_SEC;
  uint16_t mistCooldownS = DEFAULT_MIST_COOLDOWN_SEC;

  float tankFullCm       = DEFAULT_TANK_FULL_CM;
  float tankEmptyCm      = DEFAULT_TANK_EMPTY_CM;
  float waterLowPct      = DEFAULT_WATER_LOW_PCT;
  float waterHighPct     = DEFAULT_WATER_HIGH_PCT;
  uint16_t pumpMaxRunSec = DEFAULT_PUMP_MAX_RUN_SEC;

  uint16_t lightMornStart = DEFAULT_LIGHT_MORN_START;
  uint16_t lightMornEnd   = DEFAULT_LIGHT_MORN_END;
  uint16_t lightEveStart  = DEFAULT_LIGHT_EVE_START;
  uint16_t lightEveEnd    = DEFAULT_LIGHT_EVE_END;
};

CoopConfig cfg;

// ============================================================================
// STRUKTUR TELEMETRI & STATUS KANDANG (4x DHT11 + 1x DS18B20)
// ============================================================================
struct DhtZone {
  float   temp      = NAN;
  float   hum       = NAN;
  bool    ok        = false;
  uint8_t failCount = 0;
};

struct SensorData {
  DhtZone dhtZones[4];
  float   tempCoopAvg = NAN;
  float   tempCoopMax = NAN;
  float   tempDelta   = 0.0f;
  float   humCoopAvg  = NAN;
  float   humCoopMax  = NAN;
  bool    anyHumOk    = false;

  float   dsTemp = NAN;
  bool    dsOk   = false;

  float   thi = NAN;
  String  thermalStatus = "INIT";

  int     gasAdcRaw = 0;
  float   gasAdcEma = 0.0f;
  float   gasVoltage = 0.0f;
  bool    gasPreheating = true;
  String  gasStatus = "PREHEAT";

  float   waterDistCm = NAN;
  float   waterPct    = NAN;
  bool    waterSensorOk = false;
  bool    floatSwitchFull = false;
};

struct ActuatorState {
  bool r1Mist  = false;
  bool r2Fan   = false;
  bool r3Water = false;
  bool r4Light = false;

  bool mistInCooldown = false;
  unsigned long mistStateStartMs = 0;

  unsigned long waterPumpStartMs = 0;
  float waterStartPct = 0.0f;
  bool  waterPumpFault = false;
  String waterFaultReason = "";

  bool arduinoOnline = false;
  unsigned long lastArduinoPongMs = 0;
};

SensorData    data;
ActuatorState act;

// Variabel Timer Non-Blocking
unsigned long bootMs             = 0;
unsigned long lastSensorCycleMs  = 0;
unsigned long dsRequestMs        = 0;
bool          dsConversionActive = false;
unsigned long lastHeartbeatMs    = 0;
unsigned long lastTelemetryMs    = 0;
unsigned long lastWifiRetryMs    = 0;
unsigned long btnPressStartMs    = 0;
bool          ntpSynced          = false;
bool          mdnsStarted        = false;

// ============================================================================
// PROTOTIPE FUNGSI ANTAR-MODUL (.ino TABS)
// ============================================================================
// 01_system_storage.ino
void initWatchdog();
void loadConfig();
void saveConfig();

// 02_wifi_time.ino
void setupNetworkAndWebServer();
void connectStaIfConfigured();
void checkWiFiResetButton();
bool getCurrentMinutesOfDay(int& minutesOut);

// 03_sensors.ino
void startDs18Conversion();
void readDs18Result();
void readAllDhtSensors();
void readGasSensor();
float measureSinglePingCm();
void readUltrasonicSensor();
void computeMetrics();

// 04_automation.ino
void evaluateAutomation();

// 05_relays_uart.ino
void applyRelays(bool forceSend);
void sendToArduino(const String& cmd);
void pollArduinoSerial();

// 06_telemetry_api.ino
String buildTelemetryJson(bool includeLocalConfig);
void sendTelemetryAndSyncConfig();
void processServerResponse(const String& payload);

// 07_cli_diagnostics.ino
void printStatusToSerial();
void handleSerialCli();

// 08_local_web_server.ino
void handleHttpRoot();
void handleHttpStatus();
void handleHttpControl();
void handleHttpSettings();

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(400);
  bootMs = millis();

  Serial.println("\n============================================================");
  Serial.println("  BANUAMANU SMART LAYER COOP — ESP32 CONTROLLER v2.1");
  Serial.println("  Sensor: 4x DHT11 + 1x DS18B20 + Gas MQ + Ultrasonik");
  Serial.println("============================================================");

  // 1. Konfigurasi Pin
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  for (int i = 0; i < 4; i++) {
    pinMode(DHT_PINS[i], INPUT_PULLUP);
  }
  pinMode(PIN_US_TRIG, OUTPUT);
  digitalWrite(PIN_US_TRIG, LOW);
  pinMode(PIN_US_ECHO, INPUT);
  pinMode(PIN_BTN_WIFI_RESET, INPUT_PULLUP);

#if USE_FLOAT_SWITCH
  pinMode(PIN_FLOAT_FULL, INPUT_PULLUP);
#endif

#if USE_ARDUINO_SLAVE
  Serial2.begin(UART_BAUDRATE, SERIAL_8N1, PIN_UART_RX2, PIN_UART_TX2);
  Serial.printf("[UART2] Aktif pada RX=%d, TX=%d (%d bps)\n",
                PIN_UART_RX2, PIN_UART_TX2, UART_BAUDRATE);
#else
  pinMode(DIRECT_RELAY1_PIN, OUTPUT);
  pinMode(DIRECT_RELAY2_PIN, OUTPUT);
  pinMode(DIRECT_RELAY3_PIN, OUTPUT);
  pinMode(DIRECT_RELAY4_PIN, OUTPUT);
  act.arduinoOnline = true;
#endif

  // 2. Muat konfigurasi dari NVS
  loadConfig();

  // 3. Inisialisasi 4x DHT11 & 1x DS18B20 Waterproof
  for (int i = 0; i < 4; i++) {
    dhtList[i]->begin();
  }
  dsWaterproof.begin();
  dsWaterproof.setWaitForConversion(false);
  Serial.printf("[DS18B20] Pin D%d -> Terdeteksi: %d sensor\n",
                PIN_DS18_WATERPROOF, dsWaterproof.getDeviceCount());

  // 4. Pastikan semua relay OFF saat awal booting
  applyRelays(true);

  // 5. Aktifkan Wi-Fi Dual Mode (AP 192.168.4.1 untuk HP + STA Rumah) & Web Server
  setupNetworkAndWebServer();

  // 6. Aktifkan Watchdog Hardware (Core ESP32 v2.x & v3.x)
  initWatchdog();

  // Mulai pembacaan sensor pertama
  startDs18Conversion();
  Serial.println("[SISTEM] Siap! Sambung HP ke Wi-Fi '" LOCAL_AP_SSID "' -> buka http://192.168.4.1");
}

// ============================================================================
// LOOP UTAMA (NON-BLOCKING)
// ============================================================================
void loop() {
  esp_task_wdt_reset();
  unsigned long now = millis();

  // 1. Layani Browser HP (Local Web Server Port 80 + Captive Portal DNS)
  dnsServer.processNextRequest();
  webServer.handleClient();

  // 2. Komunikasi Arduino, CLI Serial Monitor & Tombol Reset Wi-Fi
  pollArduinoSerial();
  handleSerialCli();
  checkWiFiResetButton();

  // 3. Siklus Akuisisi Sensor (Tiap 3 detik, non-blocking)
  if (!dsConversionActive && (now - lastSensorCycleMs >= SENSOR_INTERVAL_MS)) {
    startDs18Conversion();
  }
  if (dsConversionActive && (now - dsRequestMs >= 800)) {
    dsConversionActive = false;
    lastSensorCycleMs = now;

    readDs18Result();
    readAllDhtSensors();
    readGasSensor();
    readUltrasonicSensor();
    computeMetrics();

    // Otomatisasi berjalan 100% lokal (Offline-First)
    evaluateAutomation();
    applyRelays(false);
  }

  // 4. Heartbeat & Sinkronisasi Periodik ke Arduino Safety Controller (Tiap 5 detik)
#if USE_ARDUINO_SLAVE
  if (now - lastHeartbeatMs >= UART_HEARTBEAT_MS) {
    lastHeartbeatMs = now;
    applyRelays(true);
    if (now - act.lastArduinoPongMs > 20000UL) {
      act.arduinoOnline = false;
    }
  }
#endif

  // 5. Pengelolaan Wi-Fi Rumah (STA), mDNS, NTP & Sinkronisasi Cloud banuamanu.id
  if (strlen(cfg.staSsid) > 0) {
    if (WiFi.status() != WL_CONNECTED) {
      if (now - lastWifiRetryMs >= WIFI_RETRY_INTERVAL_MS) {
        lastWifiRetryMs = now;
        Serial.printf("[WIFI-STA] Menyambung ke %s...\n", cfg.staSsid);
        WiFi.begin(cfg.staSsid, cfg.staPass);
      }
    } else {
      if (!mdnsStarted) {
        if (MDNS.begin(MDNS_HOSTNAME)) {
          mdnsStarted = true;
          Serial.printf("[mDNS] Aktif: http://%s.local (IP: %s)\n",
                        MDNS_HOSTNAME, WiFi.localIP().toString().c_str());
        }
        configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER_1, NTP_SERVER_2);
      }
      if (!ntpSynced) {
        struct tm ti;
        if (getLocalTime(&ti, 20)) {
          ntpSynced = true;
          Serial.printf("[NTP] Sinkron: %02d:%02d:%02d\n", ti.tm_hour, ti.tm_min, ti.tm_sec);
        }
      }
      if (cfg.cloudEnabled && (now - lastTelemetryMs >= TELEMETRY_INTERVAL_MS)) {
        lastTelemetryMs = now;
        sendTelemetryAndSyncConfig();
      }
    }
  }
}
