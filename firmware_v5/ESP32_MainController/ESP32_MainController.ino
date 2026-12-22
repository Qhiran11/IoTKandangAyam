/*
 * ============================================================================
 * BANUAMANU SMART LAYER COOP — ESP32 MAIN CONTROLLER (FIRMWARE v5.0 DUAL-CORE RTOS)
 * ============================================================================
 * Pembaruan Utama v5.0:
 *   1. Tepat 48 Variabel Dinamis Tanpa Hardcode (39 di Tab Ubah Variabel +
 *      9 di Tab Jaringan & Web, tersimpan permanen di NVS "banuamanu50").
 *   2. Kontrol Lampu 100% Berbasis WAKTU: default 18:00 - 22:00 (sisanya MATI!),
 *      dilengkapi Auto-Sync Jam dari Browser HP (tetap akurat walau 100% offline!).
 *   3. Penghapusan Total Sensor Gas MQ (Pin D32 kini kosong aman / cadangan ADC1).
 *   4. Tab Khusus "Tabel Sensor" Independen berurut:
 *      Suhu 1 (D33), Suhu 2 (D18), Suhu 3 (D19), Suhu 4 (D21),
 *      Suhu 5 Waterproof (D4), dan Sensor Jarak Ultrasonik (D25/D26 + Float D27).
 *   5. Solusi Tuntas Masalah Relay & Fitur Tukar Relay Real-Time:
 *      - Widget "Tukar Relay Real-Time" 1-klik (mis. tukar Lampu <-> Pompa Air!)
 *      - Pengaturan Polaritas Invert per-channel (inv_r1..inv_r4) jika ada modul
 *        relay yang menyala/mati terbalik!
 *      - Snapshot mulus saat pindah AUTO -> MANUAL (relay lain tidak ikut loncat!)
 *      - Pengaturan Pump Interlock + notifikasi jelas di layar HP
 *      - Jeda UART2 non-blocking ditingkatkan ke 40 ms (anti drop paket ke Uno!)
 *   6. Auto-Return ke Mode AUTO saat Putus / Keluar dari Localhost:
 *      Begitu HP disconnect >5 detik dari Hotspot atau Localhost AP mati
 *      (timeout 60 dtk / klik Matikan AP), sistem otomatis kembali ke MODE AUTO
 *      dan mengembalikan seluruh relay ke kondisi otomatis / jadwal semestinya!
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
#include <sys/time.h>
#include <esp_task_wdt.h>
#include <esp_system.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>

#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <ArduinoJson.h>

#include "config.h"
#include "web_ui.h"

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
// BITMASK DIAGNOSA FAULT & FAILSAFE PROFESIONAL (TANPA SENSOR GAS)
// ============================================================================
enum FaultBits : uint16_t {
  FAULT_NONE            = 0x0000,
  FAULT_DHT1            = (1 << 0),  // Sensor Suhu 1 (D33) error
  FAULT_DHT2            = (1 << 1),  // Sensor Suhu 2 (D18) error
  FAULT_DHT3            = (1 << 2),  // Sensor Suhu 3 (D19) error
  FAULT_DHT4            = (1 << 3),  // Sensor Suhu 4 (D21) error
  FAULT_DS18B20         = (1 << 4),  // Sensor Suhu 5 Waterproof (D4) error
  FAULT_ULTRASONIC      = (1 << 5),  // Sensor Jarak Ultrasonik (D25/D26) error
  FAULT_ALL_TEMP_LOST   = (1 << 6),  // KRITIS: Seluruh sensor suhu mati -> Kipas PAKSA ON!
  FAULT_WATER_PUMP      = (1 << 7),  // KRITIS: Pompa air terkunci (Dry-Run / Timeout / Bocor)
  FAULT_ARDUINO_COMM    = (1 << 8),  // PERINGATAN: Arduino Uno tidak membalas (NO_ACK)
  FAULT_EXTREME_HEAT    = (1 << 9),  // KRITIS: Heat Stress ekstrem (THI >= 78 / T >= 32C)
  FAULT_RESET_ABNORMAL  = (1 << 10)  // PERINGATAN: Boot terakhir akibat Brownout/WDT/Panic!
};

const uint16_t CRITICAL_FAULT_MASK =
  FAULT_ALL_TEMP_LOST | FAULT_WATER_PUMP | FAULT_EXTREME_HEAT;

const uint16_t SENSOR_WARNING_MASK =
  FAULT_DHT1 | FAULT_DHT2 | FAULT_DHT3 | FAULT_DHT4 | FAULT_DS18B20 | FAULT_ULTRASONIC;

// Perintah antar-Core (Core 1 -> Core 0 LocalWebTask) melalui FreeRTOS Queue
enum NetCmdType : uint8_t {
  NET_CMD_AP_START = 1,
  NET_CMD_AP_EXTEND,
  NET_CMD_AP_STOP,
  NET_CMD_WIFI_RESET,
  NET_CMD_WIFI_RECONNECT,
  NET_CMD_TZ_UPDATE,
  NET_CMD_CLOUD_SEND_NOW
};

struct NetCmd {
  NetCmdType type;
  char       reason[24];
};

// ============================================================================
// OBJEK HARDWARE, RTOS PRIMITIVES & STORAGE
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

SemaphoreHandle_t xStateMutex   = NULL;
SemaphoreHandle_t xNvsMutex     = NULL;
QueueHandle_t     xNetCmdQueue  = NULL;
TaskHandle_t      hWebTask      = NULL;
TaskHandle_t      hCloudTask    = NULL;

volatile bool gForceControlEval = false;
volatile bool gForceRelaySync   = false;
volatile bool gForceCloudNow    = false;
volatile bool gNeedSaveConfig   = false;

// ============================================================================
// STRUKTUR KONFIGURASI DINAMIS (TEPAT 48 VARIABEL NVS, POD ZERO-HEAP!)
// ============================================================================
struct CoopConfig {
  // Runtime Mode (selalu otomatis balik ke AUTO saat boot & saat keluar Localhost!)
  bool     autoMode         = true;
  bool     manualR1Mist     = false;
  bool     manualR2Fan      = false;
  bool     manualR3Water    = false;
  bool     manualR4Light    = false;

  // Grup 1 (10): Tangki Air Minum & Ultrasonik
  float    tankFullCm       = DEFAULT_TANK_FULL_CM;
  float    tankEmptyCm      = DEFAULT_TANK_EMPTY_CM;
  float    usMinValidCm     = DEFAULT_US_MIN_VALID_CM;
  float    waterLowPct      = DEFAULT_WATER_LOW_PCT;
  float    waterHighPct     = DEFAULT_WATER_HIGH_PCT;
  uint16_t pumpMaxRunSec    = DEFAULT_PUMP_MAX_RUN_SEC;
  uint16_t pumpDryRunSec    = DEFAULT_PUMP_DRYRUN_SEC;
  uint8_t  pumpMaxPerHour   = DEFAULT_PUMP_MAX_PER_HR;
  bool     useFloatSwitch   = DEFAULT_USE_FLOAT_SWITCH;
  bool     usEnabled        = DEFAULT_US_ENABLED;

  // Grup 2 (6): Kontrol Kipas Exhaust (Hysteresis)
  float    fanTempOn        = DEFAULT_FAN_TEMP_ON;
  float    fanTempOff       = DEFAULT_FAN_TEMP_OFF;
  float    fanThiOn         = DEFAULT_FAN_THI_ON;
  float    fanThiOff        = DEFAULT_FAN_THI_OFF;
  float    fanRhOn          = DEFAULT_FAN_RH_ON;
  float    fanRhOff         = DEFAULT_FAN_RH_OFF;

  // Grup 3 (5): Kontrol Penyemprot Embun / Misting
  float    mistTempOn       = DEFAULT_MIST_TEMP_ON;
  float    mistTempOff      = DEFAULT_MIST_TEMP_OFF;
  float    mistMaxRh        = DEFAULT_MIST_MAX_RH;
  uint16_t mistOnSec        = DEFAULT_MIST_ON_SEC;
  uint16_t mistCooldownS    = DEFAULT_MIST_COOLDOWN_SEC;

  // Grup 4 (5): Kalibrasi Offset & Peran Sensor Suhu
  float    dhtTempOffset    = DEFAULT_DHT_TEMP_OFFSET;
  float    dhtHumOffset     = DEFAULT_DHT_HUM_OFFSET;
  bool     dht4InsideCoop   = DEFAULT_DHT4_INSIDE_COOP;
  bool     ds18InCoopAvg    = DEFAULT_DS18_IN_COOP_AVG;
  float    waterTempWarnC   = DEFAULT_WATER_TEMP_WARN_C;

  // Grup 5 (4): Jadwal Lampu Berbasis Waktu (18:00 - 22:00) & Zona Waktu
  bool     lightEnabled     = DEFAULT_LIGHT_ENABLED;
  uint16_t lightStartMin    = DEFAULT_LIGHT_START_MIN; // 18:00 (1080)
  uint16_t lightEndMin      = DEFAULT_LIGHT_END_MIN;   // 22:00 (1320)
  int8_t   gmtOffsetHr      = DEFAULT_GMT_OFFSET_HR;

  // Grup 6 (9): Flexible Relay Channel Mapping + Polaritas Invert + Interlock
  uint8_t  chMist           = DEFAULT_CH_MIST;
  uint8_t  chFan            = DEFAULT_CH_FAN;
  uint8_t  chWater          = DEFAULT_CH_WATER;
  uint8_t  chLight          = DEFAULT_CH_LIGHT;
  bool     invR1            = DEFAULT_INV_R1;
  bool     invR2            = DEFAULT_INV_R2;
  bool     invR3            = DEFAULT_INV_R3;
  bool     invR4            = DEFAULT_INV_R4;
  bool     pumpInterlock    = DEFAULT_PUMP_INTERLOCK;

  // Grup 7 (9): Smart Localhost, Fallback Manual & Website Cloud
  uint16_t manualTimeoutMin = DEFAULT_MANUAL_TIMEOUT_MIN;
  uint16_t apDurationSec    = DEFAULT_AP_DURATION_SEC;
  uint16_t telemetrySec     = DEFAULT_TELEMETRY_SEC;
  bool     cloudEnabled     = DEFAULT_CLOUD_ENABLED;
  char     staSsid[64]      = DEFAULT_STA_SSID;
  char     staPass[64]      = DEFAULT_STA_PASS;
  char     apiUrl[128]      = DEFAULT_API_URL;
  char     deviceId[40]     = DEVICE_ID;
  char     apiKey[96]       = DEVICE_API_KEY;
};

// ============================================================================
// STRUKTUR DATA SENSOR, AKTUATOR, FAILSAFE & HOTSPOT (POD ZERO-HEAP!)
// ============================================================================
struct DhtZone {
  float   temp       = NAN;
  float   hum        = NAN;
  bool    ok         = false;
  uint8_t failCount  = 0;
  uint8_t spikeCount = 0;
};

struct SensorData {
  DhtZone dhtZones[4];
  float   tempCoopAvg = NAN;
  float   tempCoopMax = NAN;
  float   tempDelta   = 0.0f;
  float   humCoopAvg  = NAN;
  float   humCoopMax  = NAN;
  bool    anyHumOk    = false;

  float   dsTemp      = NAN;
  bool    dsOk        = false;
  uint8_t dsFailCount = 0;

  float   thi = NAN;
  char    thermalStatus[16] = "INIT";

  float   waterDistCm     = NAN;
  float   waterPct        = NAN;
  bool    waterSensorOk   = false;
  uint8_t usFailCount     = 0;
  bool    floatSwitchFull = false;
};

struct ActuatorState {
  bool r1Mist  = false;
  bool r2Fan   = false;
  bool r3Water = false;
  bool r4Light = false;

  unsigned long relayChangedMs[4]    = {0, 0, 0, 0};
  bool          mistInCooldown       = false;
  unsigned long mistStateStartMs     = 0;

  unsigned long waterPumpStartMs     = 0;
  float         waterStartPct        = 0.0f;
  bool          waterPumpFault       = false;
  char          waterFaultReason[32] = "";
  unsigned long pumpHourWindowStart  = 0;
  uint8_t       pumpCyclesThisHour   = 0;

  unsigned long manualActivityMs     = 0;
  char          lastNotice[48]       = "";

  bool          arduinoOnline        = false;
  unsigned long lastArduinoPongMs    = 0;
};

struct HealthState {
  uint16_t      faultMask           = FAULT_NONE;
  char          lastResetReason[16] = "POWERON";
  uint32_t      bootCount           = 0;
  uint32_t      abnormalResetCnt    = 0;
  uint8_t       cloudFailStreak     = 0;
  unsigned long cloudNextTryMs      = 0;
};

struct HotspotState {
  bool          apActive         = false;
  bool          webServerActive  = false;
  unsigned long apStartedMs      = 0;
  unsigned long apDeadlineMs     = 0;
  uint8_t       apClients        = 0;
  bool          hadClientSession = false;
  unsigned long clientGoneMs     = 0;
};

struct ClockState {
  bool synced     = false;
  char source[12] = "UNSYNC"; // "NTP", "HP_BROWSER", atau "UNSYNC"
};

struct SystemSnapshot {
  CoopConfig    cfg;
  SensorData    data;
  ActuatorState act;
  HealthState   health;
  HotspotState  apState;
  ClockState    clk;
};

CoopConfig    cfg;
SensorData    data;
ActuatorState act;
HealthState   health;
HotspotState  apState;
ClockState    clk;

unsigned long bootMs            = 0;
unsigned long lastControlEvalMs = 0;
unsigned long lastHeartbeatMs   = 0;
unsigned long lastTelemetryMs   = 0;
unsigned long lastWifiRetryMs   = 0;
unsigned long btnPressStartMs   = 0;
bool          btnLongHandled    = false;
bool          mdnsStarted       = false;

// ============================================================================
// PROTOTIPE FUNGSI ANTAR-MODUL (01 .. 09)
// ============================================================================
// 01_system_storage.ino
void initWatchdog();
void recordBootDiagnostics();
bool sanitizeConfigStruct(CoopConfig& c);
bool sanitizeConfig();
void applyFactoryDefaults();
void loadConfig();
void saveConfig();
void captureSnapshot(SystemSnapshot& snap);

// 02_wifi_time.ino
void postNetCommand(NetCmdType type, const char* reason);
void revertToAutoMode(const char* reason);
void setClockFromEpoch(int64_t epochUtc, const char* source);
bool getLocalClockFormatted(char* outBuf, size_t outLen, int& minutesOut);
void initNetworkSubsystem();
void startHotspot(const char* reason, unsigned long durationSec);
void touchSmartHotspot(const char* reason);
void extendHotspot(unsigned long extraSec);
void stopHotspot(const char* reason);
uint32_t getHotspotRemainingSec();
void maintainHotspotAndWiFi();
void connectStaIfConfigured();
void checkPushButton();
bool getCurrentMinutesOfDay(int& minutesOut);
void localWebTask(void* param);
void cloudSyncTask(void* param);

// 03_sensors.ino
void stepSensorsNonBlocking();
void computeMetricsLocked();

// 04_automation.ino
void evaluateAutomationLocked();

// 05_relays_uart.ino
void applyRelays(bool forceSend);
void serviceUartTxQueue();
void pollArduinoSerial();

// 06_telemetry_api.ino
String buildLiveJsonFromSnapshot(const SystemSnapshot& s, bool includeConfig);
String buildConfigOnlyJsonFromSnapshot(const SystemSnapshot& s);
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
void handleHttpLive();
void handleHttpConfigGet();
void handleHttpStatus();
void handleHttpControl();
void handleHttpSwapRelay();
void handleHttpTimeSync();
void handleHttpSettings();
void handleHttpApAction();
void handleHttpFactoryReset();

// 09_led_failsafe.ino
void initStatusLed();
void evaluateSystemFaultsLocked();
void updateStatusLed();
String formatFaultSummaryFromMask(uint16_t mask);
String formatFaultSummary();

// ============================================================================
// SETUP (CORE 1)
// ============================================================================
void setup() {
  DBG_BEGIN(115200);
  delay(350);
  bootMs = millis();

  DBG_PRINTLN("\n================================================================");
  DBG_PRINTLN("  BANUAMANU SMART LAYER COOP - ESP32 CONTROLLER v5.0 (RTOS)");
  DBG_PRINTLN("  48 Vars | Lamp 18:00-22:00 | No Gas | Swap/Invert | Auto-Return");
  DBG_PRINTLN("================================================================");

  xStateMutex  = xSemaphoreCreateMutex();
  xNvsMutex    = xSemaphoreCreateMutex();
  xNetCmdQueue = xQueueCreate(10, sizeof(NetCmd));

  initStatusLed();
  recordBootDiagnostics();

  for (int i = 0; i < 4; i++) {
    pinMode(DHT_PINS[i], INPUT_PULLUP);
  }
  pinMode(PIN_US_TRIG, OUTPUT);
  digitalWrite(PIN_US_TRIG, LOW);
  pinMode(PIN_US_ECHO, INPUT);
  pinMode(PIN_FLOAT_FULL, INPUT_PULLUP);
  pinMode(PIN_BTN_LOCALHOST, INPUT_PULLUP);

#if USE_ARDUINO_SLAVE
  Serial2.begin(UART_BAUDRATE, SERIAL_8N1, PIN_UART_RX2, PIN_UART_TX2);
  DBG_PRINTF("[UART2] RX=D%d, TX=D%d (%d bps, spacing=%lu ms, protokol=%s)\n",
             PIN_UART_RX2, PIN_UART_TX2, UART_BAUDRATE, UART_TX_SPACING_MS,
             UART_USE_ATOMIC_PROTOCOL ? "ATOMIC" : "R1..R4_UNO");
#else
  pinMode(DIRECT_RELAY1_PIN, OUTPUT);
  pinMode(DIRECT_RELAY2_PIN, OUTPUT);
  pinMode(DIRECT_RELAY3_PIN, OUTPUT);
  pinMode(DIRECT_RELAY4_PIN, OUTPUT);
  act.arduinoOnline = true;
#endif

  loadConfig();
  // Boot selalu masuk Mode AUTO aman!
  cfg.autoMode            = true;
  act.manualActivityMs    = bootMs;
  act.pumpHourWindowStart = bootMs;

  for (int i = 0; i < 4; i++) {
    dhtList[i]->begin();
  }
  dsWaterproof.begin();
  dsWaterproof.setWaitForConversion(false);
  DBG_PRINTF("[DS18B20] Pin D%d -> Terdeteksi: %d sensor\n",
             PIN_DS18_WATERPROOF, dsWaterproof.getDeviceCount());

  applyRelays(true);

  vTaskPrioritySet(NULL, RTOS_CTRL_PRIORITY);

  xTaskCreatePinnedToCore(
    localWebTask, "LocalWebTask",
    RTOS_WEB_STACK_BYTES, NULL,
    RTOS_WEB_PRIORITY, &hWebTask, RTOS_WEB_CORE
  );
  xTaskCreatePinnedToCore(
    cloudSyncTask, "CloudSyncTask",
    RTOS_CLOUD_STACK_BYTES, NULL,
    RTOS_CLOUD_PRIORITY, &hCloudTask, RTOS_CLOUD_CORE
  );

  initWatchdog();

  DBG_PRINTF("[SISTEM] Siap! Tekan Push Button D%d -> Localhost ON (%u dtk Smart Timer) + LED D%d.\n",
             PIN_BTN_LOCALHOST, cfg.apDurationSec, PIN_LED_STATUS);
  DBG_PRINTLN("[CLI] Perintah: STATUS | JSON | AP_ON | AP_OFF | PAUSE | RESET_FAULT | FACTORY | SEND_NOW");
}

// ============================================================================
// LOOP UTAMA (CORE 1 - REAL-TIME SENSOR, FAILSAFE & AKTUATOR, 0 BLOCKING!)
// ============================================================================
void loop() {
  esp_task_wdt_reset();
  unsigned long now = millis();

  checkPushButton();
  updateStatusLed();
  serviceUartTxQueue();
  pollArduinoSerial();
  handleSerialCli();
  serviceSerialAutoMonitor();

  stepSensorsNonBlocking();

  bool doEval = gForceControlEval || (now - lastControlEvalMs >= CONTROL_EVAL_INTERVAL_MS);
  if (doEval) {
    gForceControlEval = false;
    lastControlEvalMs = now;

    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    computeMetricsLocked();
    evaluateAutomationLocked();
    evaluateSystemFaultsLocked();
    xSemaphoreGive(xStateMutex);

    if (gNeedSaveConfig) {
      gNeedSaveConfig = false;
      saveConfig();
    }

    bool forceTx = gForceRelaySync;
    gForceRelaySync = false;
    applyRelays(forceTx);
  }

#if USE_ARDUINO_SLAVE
  if (now - lastHeartbeatMs >= UART_HEARTBEAT_MS) {
    lastHeartbeatMs = now;
    applyRelays(true);
    xSemaphoreTake(xStateMutex, portMAX_DELAY);
    if (now - act.lastArduinoPongMs > 20000UL) {
      act.arduinoOnline = false;
    }
    xSemaphoreGive(xStateMutex);
  }
#endif

  vTaskDelay(pdMS_TO_TICKS(10));
}
