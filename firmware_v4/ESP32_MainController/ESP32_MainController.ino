/*
 * ============================================================================
 * BANUAMANU SMART LAYER COOP — ESP32 MAIN CONTROLLER (FIRMWARE v4.1 DUAL-CORE RTOS)
 * ============================================================================
 * Upgrade v4.1 (Zero-Lag Dual-Core FreeRTOS):
 *   1. Arsitektur Dual-Core FreeRTOS (Bebas Freeze & Lag saat Hotspot Aktif!):
 *      - CORE 0 : Wi-Fi Driver + LocalWebTask (HTTP Port 80 & DNS) + CloudSyncTask
 *      - CORE 1 : Sensor Staggered State Machine + Otomatisasi + Failsafe 8-Lapis
 *                 + Non-Blocking UART2 TX Queue + Push Button D14 + LED D23 + CLI
 *      - Seluruh akses struct bersama dilindungi Mutex (xStateMutex & xNvsMutex),
 *        bebas String heap di struct agar snapshot antar-core cepat & anti-crash!
 *   2. 100% Bebas delay() Blocking pada Sensor & Relay:
 *      - 4x DHT22 dibaca bergiliran (1 sensor / 600 ms) agar tak ganggu Wi-Fi.
 *      - Ultrasonik 7-sampel median dijalankan 1 ping / 65 ms (tanpa delay(30)!).
 *      - UART2 R1..R4 memakai TX Queue non-blocking (tanpa 4x delay(25)!).
 *      - Cloud HTTPS & Serial Auto-Print jeda otomatis saat Localhost AP melayani HP.
 *   3. Smart Timer Localhost 60 Detik (Push Button D14 + LED D23):
 *      - Mati saat boot -> tekan D14 nyala 60 dtk -> otomatis reset 60 dtk selama
 *        Anda aktif klik/ketik/simpan di Web HP (maks 15 mnt), lalu mati otomatis
 *        60 dtk setelah idle!
 *   4. 42 Variabel Dinamis Tanpa Hardcode termasuk Flexible Relay Channel Mapping
 *      (tukar bebas R1..R4 untuk Mist/Kipas/Pompa/Lampu dari Web HP, anti-duplikat!).
 *   5. Endpoint Web Ringan (/api/live ~750 B vs /api/config) + Mode Hemat Refresh
 *      (Auto Live / Manual Baca / Tahan Pantau Cepat).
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
// BITMASK DIAGNOSA FAULT & FAILSAFE PROFESIONAL
// ============================================================================
enum FaultBits : uint16_t {
  FAULT_NONE            = 0x0000,
  FAULT_DHT1            = (1 << 0),  // Sensor DHT #1 (D33) tidak terbaca / anomali
  FAULT_DHT2            = (1 << 1),  // Sensor DHT #2 (D18) tidak terbaca / anomali
  FAULT_DHT3            = (1 << 2),  // Sensor DHT #3 (D19) tidak terbaca / anomali
  FAULT_DHT4            = (1 << 3),  // Sensor DHT #4 (D21) tidak terbaca / anomali
  FAULT_DS18B20         = (1 << 4),  // Probe DS18B20 Waterproof (D4) tidak terbaca
  FAULT_ULTRASONIC      = (1 << 5),  // Sensor Ultrasonik (D25/D26) error (jika usEnabled)
  FAULT_ALL_TEMP_LOST   = (1 << 6),  // KRITIS: Seluruh sensor suhu mati -> Kipas PAKSA ON!
  FAULT_WATER_PUMP      = (1 << 7),  // KRITIS: Pompa air terkunci (Dry-Run / Timeout / Bocor)
  FAULT_ARDUINO_COMM    = (1 << 8),  // PERINGATAN: Arduino Uno/Mega tidak membalas (NO_ACK)
  FAULT_EXTREME_HEAT    = (1 << 9),  // KRITIS: Heat Stress ekstrem (THI >= 78 / T >= 32C)
  FAULT_GAS_DANGER      = (1 << 10), // KRITIS: Gas amonia level BAHAYA
  FAULT_RESET_ABNORMAL  = (1 << 11)  // PERINGATAN: Boot terakhir akibat Brownout/WDT/Panic!
};

const uint16_t CRITICAL_FAULT_MASK =
  FAULT_ALL_TEMP_LOST | FAULT_WATER_PUMP | FAULT_EXTREME_HEAT | FAULT_GAS_DANGER;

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

// Flag atomik cepat untuk memicu evaluasi instan di Core 1 setelah aksi Web/Cloud
volatile bool gForceControlEval = false;
volatile bool gForceRelaySync   = false;
volatile bool gForceCloudNow    = false;
volatile bool gNeedSaveConfig   = false;

// ============================================================================
// STRUKTUR KONFIGURASI DINAMIS (42 VARIABEL, POD ZERO-HEAP, THREAD-SAFE!)
// ============================================================================
struct CoopConfig {
  // Mode & Manual Override
  bool     autoMode         = true;
  bool     manualR1Mist     = false;
  bool     manualR2Fan      = false;
  bool     manualR3Water    = false;
  bool     manualR4Light    = false;
  uint16_t manualTimeoutMin = DEFAULT_MANUAL_TIMEOUT_MIN;

  // Grup 1: Tangki Air Minum & Ultrasonik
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

  // Grup 2: Kontrol Kipas (R2)
  float    fanTempOn        = DEFAULT_FAN_TEMP_ON;
  float    fanTempOff       = DEFAULT_FAN_TEMP_OFF;
  float    fanThiOn         = DEFAULT_FAN_THI_ON;
  float    fanThiOff        = DEFAULT_FAN_THI_OFF;
  float    fanRhOn          = DEFAULT_FAN_RH_ON;
  float    fanRhOff         = DEFAULT_FAN_RH_OFF;

  // Grup 3: Kontrol Penyemprot Embun (R1)
  float    mistTempOn       = DEFAULT_MIST_TEMP_ON;
  float    mistTempOff      = DEFAULT_MIST_TEMP_OFF;
  float    mistMaxRh        = DEFAULT_MIST_MAX_RH;
  uint16_t mistOnSec        = DEFAULT_MIST_ON_SEC;
  uint16_t mistCooldownS    = DEFAULT_MIST_COOLDOWN_SEC;

  // Grup 4: Sensor Gas MQ
  bool     gasEnabled       = DEFAULT_GAS_ENABLED;
  int      gasWarnAdc       = DEFAULT_GAS_WARN_ADC;
  int      gasDangerAdc     = DEFAULT_GAS_DANGER_ADC;
  int      gasSafeAdc       = DEFAULT_GAS_SAFE_ADC;

  // Grup 5: Kalibrasi Offset & Peran Sensor Suhu
  float    dhtTempOffset    = DEFAULT_DHT_TEMP_OFFSET;
  float    dhtHumOffset     = DEFAULT_DHT_HUM_OFFSET;
  bool     dht4InsideCoop   = DEFAULT_DHT4_INSIDE_COOP;
  bool     ds18InCoopAvg    = DEFAULT_DS18_IN_COOP_AVG;
  float    waterTempWarnC   = DEFAULT_WATER_TEMP_WARN_C;

  // Grup 6: Jadwal Lampu Fotoperiod (R4) & Zona Waktu
  bool     lightEnabled     = DEFAULT_LIGHT_ENABLED;
  uint16_t lightMornStart   = DEFAULT_LIGHT_MORN_START;
  uint16_t lightMornEnd     = DEFAULT_LIGHT_MORN_END;
  uint16_t lightEveStart    = DEFAULT_LIGHT_EVE_START;
  uint16_t lightEveEnd      = DEFAULT_LIGHT_EVE_END;
  int8_t   gmtOffsetHr      = DEFAULT_GMT_OFFSET_HR;

  // Grup 7: Flexible Relay Channel Mapping (1..4, wajib permutasi unik!)
  uint8_t  chMist           = DEFAULT_CH_MIST;
  uint8_t  chFan            = DEFAULT_CH_FAN;
  uint8_t  chWater          = DEFAULT_CH_WATER;
  uint8_t  chLight          = DEFAULT_CH_LIGHT;

  // Grup 8: Jaringan, Website API & Durasi Smart Localhost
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

  int     gasAdcRaw     = 0;
  float   gasAdcEma     = 0.0f;
  float   gasVoltage    = 0.0f;
  bool    gasPreheating = true;
  char    gasStatus[16] = "PREHEAT";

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

  // Anti-chatter timestamp per fungsi logis
  unsigned long relayChangedMs[4] = {0, 0, 0, 0};

  // Misting pulse state
  bool          mistInCooldown   = false;
  unsigned long mistStateStartMs = 0;

  // Pompa air minum & leak protection (sliding 1-hour counter)
  unsigned long waterPumpStartMs     = 0;
  float         waterStartPct        = 0.0f;
  bool          waterPumpFault       = false;
  char          waterFaultReason[32] = "";
  unsigned long pumpHourWindowStart  = 0;
  uint8_t       pumpCyclesThisHour   = 0;

  // Manual auto-fallback
  unsigned long manualActivityMs     = 0;

  // Arduino UART2 status
  bool          arduinoOnline        = false;
  unsigned long lastArduinoPongMs    = 0;
};

struct HealthState {
  uint16_t      faultMask        = FAULT_NONE;
  char          lastResetReason[16] = "POWERON";
  uint32_t      bootCount        = 0;
  uint32_t      abnormalResetCnt = 0;
  uint8_t       cloudFailStreak  = 0;
  unsigned long cloudNextTryMs   = 0;
};

struct HotspotState {
  bool          apActive        = false;
  bool          webServerActive = false;
  unsigned long apStartedMs     = 0;
  unsigned long apDeadlineMs    = 0;
  uint8_t       apClients       = 0;
};

struct SystemSnapshot {
  CoopConfig    cfg;
  SensorData    data;
  ActuatorState act;
  HealthState   health;
  HotspotState  apState;
};

CoopConfig    cfg;
SensorData    data;
ActuatorState act;
HealthState   health;
HotspotState  apState;

// Timer & Status Global
unsigned long bootMs            = 0;
unsigned long lastControlEvalMs = 0;
unsigned long lastHeartbeatMs   = 0;
unsigned long lastTelemetryMs   = 0;
unsigned long lastWifiRetryMs   = 0;
unsigned long btnPressStartMs   = 0;
bool          btnLongHandled    = false;
bool          ntpSynced         = false;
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
  DBG_PRINTLN("  BANUAMANU SMART LAYER COOP - ESP32 CONTROLLER v4.1 (RTOS)");
  DBG_PRINTLN("  Dual-Core Zero-Lag | Smart 60s AP | 42 Dynamic Vars | 8-Failsafe");
  DBG_PRINTLN("================================================================");

  // 0. Buat FreeRTOS Mutex & Command Queue sebelum spawn task
  xStateMutex  = xSemaphoreCreateMutex();
  xNvsMutex    = xSemaphoreCreateMutex();
  xNetCmdQueue = xQueueCreate(8, sizeof(NetCmd));

  // 1. Inisialisasi LED & Diagnosa Alasan Reset (Crash/Brownout/WDT)
  initStatusLed();
  recordBootDiagnostics();

  // 2. Konfigurasi Pin (100% Pin Fix Esp32_1 + LED D23)
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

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
  DBG_PRINTF("[UART2] RX=D%d, TX=D%d (%d bps, protokol=%s, non-blocking queue)\n",
             PIN_UART_RX2, PIN_UART_TX2, UART_BAUDRATE,
             UART_USE_ATOMIC_PROTOCOL ? "ATOMIC" : "R1..R4_UNO");
#else
  pinMode(DIRECT_RELAY1_PIN, OUTPUT);
  pinMode(DIRECT_RELAY2_PIN, OUTPUT);
  pinMode(DIRECT_RELAY3_PIN, OUTPUT);
  pinMode(DIRECT_RELAY4_PIN, OUTPUT);
  act.arduinoOnline = true;
#endif

  // 3. Muat & validasi 42 variabel dinamis dari NVS
  loadConfig();
  act.manualActivityMs    = bootMs;
  act.pumpHourWindowStart = bootMs;

  // 4. Inisialisasi Sensor
  for (int i = 0; i < 4; i++) {
    dhtList[i]->begin();
  }
  dsWaterproof.begin();
  dsWaterproof.setWaitForConversion(false);
  DBG_PRINTF("[DS18B20] Pin D%d -> Terdeteksi: %d sensor\n",
             PIN_DS18_WATERPROOF, dsWaterproof.getDeviceCount());

  // 5. Boot-safe: semua relay dipaksa OFF terlebih dahulu
  applyRelays(true);

  // 6. Naikkan prioritas loopTask (Core 1) dan luncurkan Task Core 0 (Web & Cloud)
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

  // 7. Aktifkan Task Watchdog Hardware (30 detik) untuk loop Core 1
  initWatchdog();

  DBG_PRINTF("[RTOS] Core 1 = Sensor/Kontrol/Failsafe | Core 0 = Wi-Fi/Web/Cloud\n");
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

  // 1. Input fisik, LED D23, UART2 Non-Blocking Queue & Serial CLI Non-Blocking
  checkPushButton();
  updateStatusLed();
  serviceUartTxQueue();
  pollArduinoSerial();
  handleSerialCli();
  serviceSerialAutoMonitor();

  // 2. Pembacaan Sensor Bergiliran Non-Blocking (1 langkah kecil per siklus)
  stepSensorsNonBlocking();

  // 3. Evaluasi Iklim, Otomatisasi & Failsafe 8-Lapis (tiap 500ms atau saat ada aksi Web)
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

  // 4. Heartbeat & Sinkronisasi Periodik ke Arduino Uno (tiap 5 dtk via TX Queue)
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

  // Yield 10 ms agar RTOS Scheduler & IDLE Watchdog Core 1 selalu sehat
  vTaskDelay(pdMS_TO_TICKS(10));
}
