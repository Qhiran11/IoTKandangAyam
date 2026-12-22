/*
 * ============================================================================
 * BANUAMANU SMART LAYER COOP — ESP32 MAIN CONTROLLER (FIRMWARE v3.0)
 * ============================================================================
 * Peningkatan Utama v3.0 (Patokan Konfigurasi: folder Esp32_1):
 *   1. Sakelar 1 Baris ON/OFF Serial Monitor di baris paling atas config.h:
 *      #define ENABLE_SERIAL_DEBUG  (beri "//" untuk OFF = 0 beban CPU/RAM!)
 *   2. Smart Timed Hotspot AP (Hemat Daya & Ringan):
 *      - Hotspot "BanuaManu-Coop-001" menyala 5 menit saat boot / saat dipicu,
 *        otomatis diperpanjang saat HP mengakses, dan otomatis MATI saat idle!
 *      - Tekan singkat tombol D14 (0.3-3 dtk) untuk membangunkan Hotspot 5 menit;
 *        tekan tahan >= 5 dtk untuk reset Wi-Fi rumah.
 *   3. Peta Pin & Sensor Sesuai Hasil Uji Fisik Esp32_1:
 *      - 4x DHT22/V182 (D33, D18, D19, D21) + 1x DS18B20 Waterproof (D4)
 *      - Gas MQ (D32, 1500/2500) + Ultrasonik (D25/D26, MIN_VALID = 10 cm)
 *      - Float Switch (D27) + Tombol AP/Reset (D14)
 *      - UART2 ke Arduino (RX2 = D17, TX2 = D16 sesuai Esp32_1.ino)
 *
 * Struktur Modular Multi-Tab Arduino IDE:
 *   - ESP32_MainController.ino : Entry point, struct, global, prototipe, setup(), loop()
 *   - config.h / secrets.h     : Sakelar Serial 1-baris, pin Esp32_1, Smart AP & threshold
 *   - web_ui.h                 : Dashboard HP lokal (PROGMEM) + kontrol timer Hotspot AP
 *   - 01_system_storage.ino    : Watchdog (Core v2/v3) & penyimpanan NVS (Preferences)
 *   - 02_wifi_time.ino         : Smart Timed Hotspot AP, STA, mDNS, tombol D14 & NTP
 *   - 03_sensors.ino           : 4x DHT22, 1x DS18B20, Gas MQ, Ultrasonik Median & THI
 *   - 04_automation.ino        : Logika otomatis ayam petelur Offline-First & Safety
 *   - 05_relays_uart.ino       : Eksekutor relay Dual-MCU (Atomic/Legacy) & Single-ESP32
 *   - 06_telemetry_api.ino     : JSON Builder & HTTPS Telemetry + Config (banuamanu.id)
 *   - 07_cli_diagnostics.ino   : Auto-monitor Serial & CLI (nol-beban saat OFF!)
 *   - 08_local_web_server.ino  : HTTP Server Port 80 + endpoint kontrol Hotspot AP
 *
 * Library Eksternal (4 saja): OneWire, DallasTemperature, DHT sensor library, ArduinoJson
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
// STRUKTUR KONFIGURASI DINAMIS (NVS FLASH)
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
// STRUKTUR TELEMETRI & STATUS KANDANG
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

// State Smart Timed Hotspot AP
struct HotspotState {
  bool          apActive         = false;
  bool          webServerActive  = false;
  unsigned long apStartedMs      = 0;
  unsigned long apDeadlineMs     = 0;
  unsigned long lastClientActMs  = 0;
  unsigned long staDownSinceMs   = 0;
  unsigned long lastAutoWakeMs   = 0;
};

SensorData    data;
ActuatorState act;
HotspotState  apState;

// Variabel Timer Non-Blocking
unsigned long bootMs             = 0;
unsigned long lastSensorCycleMs  = 0;
unsigned long dsRequestMs        = 0;
bool          dsConversionActive = false;
unsigned long lastHeartbeatMs    = 0;
unsigned long lastTelemetryMs    = 0;
unsigned long lastWifiRetryMs    = 0;
unsigned long btnPressStartMs    = 0;
bool          btnLongHandled     = false;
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
void initNetworkSubsystem();
void startHotspot(const char* reason, unsigned long durationSec);
void extendHotspot(unsigned long extraSec);
void stopHotspot(const char* reason);
uint32_t getHotspotRemainingSec();
void maintainHotspotAndWiFi();
void connectStaIfConfigured();
void checkApResetButton();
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
void serviceSerialAutoMonitor();

// 08_local_web_server.ino
void registerWebRoutes();
void handleHttpRoot();
void handleHttpStatus();
void handleHttpControl();
void handleHttpSettings();
void handleHttpApAction();

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  DBG_BEGIN(115200);
  delay(400);
  bootMs = millis();

  DBG_PRINTLN("\n============================================================");
  DBG_PRINTLN("  BANUAMANU SMART LAYER COOP - ESP32 CONTROLLER v3.0");
  DBG_PRINTLN("  Patokan Esp32_1: 4x DHT22 + 1x DS18B20 + MQ + Ultrasonik");
  DBG_PRINTLN("============================================================");

  // 1. Konfigurasi Pin
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  for (int i = 0; i < 4; i++) {
    pinMode(DHT_PINS[i], INPUT_PULLUP);
  }
  pinMode(PIN_US_TRIG, OUTPUT);
  digitalWrite(PIN_US_TRIG, LOW);
  pinMode(PIN_US_ECHO, INPUT);
  pinMode(PIN_BTN_AP_RESET, INPUT_PULLUP);

#if USE_FLOAT_SWITCH
  pinMode(PIN_FLOAT_FULL, INPUT_PULLUP);
#endif

#if USE_ARDUINO_SLAVE
  Serial2.begin(UART_BAUDRATE, SERIAL_8N1, PIN_UART_RX2, PIN_UART_TX2);
  DBG_PRINTF("[UART2] Aktif pada RX=D%d, TX=D%d (%d bps, protokol=%s)\n",
             PIN_UART_RX2, PIN_UART_TX2, UART_BAUDRATE,
             UART_USE_ATOMIC_PROTOCOL ? "ATOMIC" : "LEGACY");
#else
  pinMode(DIRECT_RELAY1_PIN, OUTPUT);
  pinMode(DIRECT_RELAY2_PIN, OUTPUT);
  pinMode(DIRECT_RELAY3_PIN, OUTPUT);
  pinMode(DIRECT_RELAY4_PIN, OUTPUT);
  act.arduinoOnline = true;
#endif

  // 2. Muat konfigurasi NVS
  loadConfig();

  // 3. Inisialisasi Sensor
  for (int i = 0; i < 4; i++) {
    dhtList[i]->begin();
  }
  dsWaterproof.begin();
  dsWaterproof.setWaitForConversion(false);
  DBG_PRINTF("[DS18B20] Pin D%d -> Terdeteksi: %d sensor\n",
             PIN_DS18_WATERPROOF, dsWaterproof.getDeviceCount());

  // 4. Pastikan semua relay OFF saat booting
  applyRelays(true);

  // 5. Inisialisasi Jaringan & Smart Timed Hotspot AP (otomatis mati saat idle!)
  initNetworkSubsystem();

  // 6. Aktifkan Watchdog Hardware (kompatibel ESP32 Core v2.x & v3.x)
  initWatchdog();

  // 7. Mulai konversi suhu pertama
  startDs18Conversion();
  DBG_PRINTF("[SISTEM] Siap! Hotspot '%s' aktif %lu dtk -> http://192.168.4.1\n",
             LOCAL_AP_SSID, (unsigned long)AP_INITIAL_TIMEOUT_SEC);
  DBG_PRINTLN("[CLI] Ketik: STATUS | JSON | AP_ON | AP_OFF | PAUSE | RESET_FAULT | SEND_NOW");
}

// ============================================================================
// LOOP UTAMA (NON-BLOCKING)
// ============================================================================
void loop() {
  esp_task_wdt_reset();
  unsigned long now = millis();

  // 1. Layani DNS & HTTP Server HANYA saat aktif (0 beban saat AP/Wi-Fi mati!)
  if (apState.apActive) {
    dnsServer.processNextRequest();
  }
  if (apState.webServerActive) {
    webServer.handleClient();
  }

  // 2. Komunikasi Arduino, Tombol Fisik D14 & Serial Monitor (0 beban jika OFF!)
  pollArduinoSerial();
  checkApResetButton();
  handleSerialCli();
  serviceSerialAutoMonitor();

  // 3. Siklus Akuisisi Sensor & Otomatisasi (Tiap 3 detik, 100% Offline-First)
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

    evaluateAutomation();
    applyRelays(false);
  }

  // 4. Heartbeat & Sinkronisasi ke Arduino Relay Controller (Tiap 5 detik)
#if USE_ARDUINO_SLAVE
  if (now - lastHeartbeatMs >= UART_HEARTBEAT_MS) {
    lastHeartbeatMs = now;
    applyRelays(true);
    if (now - act.lastArduinoPongMs > 20000UL) {
      act.arduinoOnline = false;
    }
  }
#endif

  // 5. Pengelolaan Smart Hotspot Timeout, Wi-Fi STA, mDNS, NTP & Cloud Sync
  maintainHotspotAndWiFi();
}
