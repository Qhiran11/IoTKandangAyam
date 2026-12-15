/*
 * ============================================================================
 * BANUAMANU SMART LAYER COOP — ESP32 MAIN CONTROLLER (v2.0)
 * ============================================================================
 * Arsitektur : Offline-First Edge Automation + HTTPS Telemetry ke banuamanu.id
 * Sensor     : 4x DS18B20 Waterproof (D4, D18, D19, D21)
 *              1x DHT22 / Modul V182 (D33)
 *              1x Sensor Gas MQ-135/MQ-137 (D32 ADC1 via Voltage Divider 1k/2k)
 *              1x Ultrasonik JSN-SR04T / HC-SR04 (D25 TRIG, D26 ECHO)
 *              1x Float Switch Anti-Banjir Opsional (D27)
 * Aktuator   : Via UART2 (RX2=D16, TX2=D17) ke Arduino Mega/Uno Relay Safety Controller
 *              R1 = Pompa Embun/Mist | R2 = Kipas Exhaust | R3 = Pompa Air Minum | R4 = Lampu Fotoperiod
 *
 * Struktur Modular Sketch (digabung otomatis oleh Arduino IDE / arduino-cli):
 *   - ESP32_MainController.ino : Header, tipe data, variabel global, setup(), loop()
 *   - config.h / secrets.h     : Peta pin, ambang batas, & kredensial lokal
 *   - 01_system_storage.ino    : Hardware Watchdog (WDT) & penyimpanan NVS (Preferences)
 *   - 02_wifi_time.ino         : WiFiManager Captive Portal, tombol reset Wi-Fi, & waktu NTP
 *   - 03_sensors.ino           : Akuisisi 4x DS18B20, DHT22, Gas MQ, Ultrasonik & kalkulasi THI
 *   - 04_automation.ino        : Mesin otomatisasi ayam petelur & safety interlocks
 *   - 05_relays_uart.ino       : Eksekusi relay (Dual-MCU UART2 / Single-ESP32)
 *   - 06_telemetry_api.ino     : Kirim telemetri HTTPS & tarik konfigurasi banuamanu.id
 *   - 07_cli_diagnostics.ino   : Diagnostik Serial Monitor & perintah CLI kalibrasi
 *
 * Prasyarat Library (Arduino IDE -> Library Manager):
 * 1. OneWire (Paul Stoffregen)
 * 2. DallasTemperature (Miles Burton)
 * 3. DHT sensor library (Adafruit) + Adafruit Unified Sensor
 * 4. ArduinoJson (Benoit Blanchon — mendukung v6 maupun v7)
 * 5. WiFiManager (tzapu) — wajib jika USE_WIFI_MANAGER = true di config.h
 * ============================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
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

// Kompatibilitas otomatis ArduinoJson v6 & v7 untuk pembuatan nested object
#if ARDUINOJSON_VERSION_MAJOR >= 7
  #define CREATE_JSON_OBJ(parent, key) ((parent)[key].to<JsonObject>())
#else
  #define CREATE_JSON_OBJ(parent, key) ((parent).createNestedObject(key))
#endif

#if USE_WIFI_MANAGER
  #include <WiFiManager.h>
#endif

// ============================================================================
// OBJEK SENSOR & STORAGE
// ============================================================================
OneWire ow1(PIN_DS18_ZONA1);
OneWire ow2(PIN_DS18_ZONA2);
OneWire ow3(PIN_DS18_ZONA3);
OneWire ow4(PIN_DS18_AIR_LUAR);

DallasTemperature ds1(&ow1);
DallasTemperature ds2(&ow2);
DallasTemperature ds3(&ow3);
DallasTemperature ds4(&ow4);

DHT dht(PIN_DHT, DHT_SENSOR_TYPE);
Preferences prefs;

// ============================================================================
// STRUKTUR KONFIGURASI DINAMIS (DISIMPAN DI NVS & BISA DIUBAH DARI WEB)
// ============================================================================
struct CoopConfig {
  bool  autoMode         = true;   // true = AUTO, false = MANUAL (override dari web)
  bool  manualR1Mist     = false;
  bool  manualR2Fan      = false;
  bool  manualR3Water    = false;
  bool  manualR4Light    = false;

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

  char  apiKey[96]       = DEVICE_API_KEY;
  char  deviceId[40]     = DEVICE_ID;
};

CoopConfig cfg;

// ============================================================================
// STRUKTUR TELEMETRI & STATUS KANDANG
// ============================================================================
struct SensorData {
  float t1 = NAN, t2 = NAN, t3 = NAN, t4 = NAN;
  bool  t1Ok = false, t2Ok = false, t3Ok = false, t4Ok = false;
  float tempCoopAvg = NAN;
  float tempCoopMax = NAN;
  float tempDelta   = 0.0f;

  float dhtTemp = NAN;
  float dhtHum  = NAN;
  bool  dhtOk   = false;
  uint8_t dhtFailCount = 0;

  float thi = NAN;
  String thermalStatus = "INIT";

  int   gasAdcRaw = 0;
  float gasAdcEma = 0.0f;
  float gasVoltage = 0.0f;
  bool  gasPreheating = true;
  String gasStatus = "PREHEAT";

  float waterDistCm = NAN;
  float waterPct    = NAN;
  bool  waterSensorOk = false;
  bool  floatSwitchFull = false;
};

struct ActuatorState {
  bool r1Mist  = false;
  bool r2Fan   = false;
  bool r3Water = false;
  bool r4Light = false;

  // State machine Misting Pulse
  bool mistInCooldown = false;
  unsigned long mistStateStartMs = 0;

  // State machine Pompa Air Minum (Anti-Dry-Run)
  unsigned long waterPumpStartMs = 0;
  float waterStartPct = 0.0f;
  bool  waterPumpFault = false;
  String waterFaultReason = "";

  // Sinkronisasi Arduino Slave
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

// ============================================================================
// DEKLARASI FUNGSI LINTAS MODUL (.ino)
// ============================================================================
// 01_system_storage.ino
void initWatchdog();
void loadConfig();
void saveConfig();

// 02_wifi_time.ino
void setupWiFi();
void checkWiFiResetButton();
bool getCurrentMinutesOfDay(int& minutesOut);

// 03_sensors.ino
void startDs18Conversion();
void readDs18Results();
void readDhtSensor();
void readGasSensor();
void readUltrasonicSensor();
float measureSinglePingCm();
void computeMetrics();

// 04_automation.ino
void evaluateAutomation();

// 05_relays_uart.ino
void applyRelays(bool forceSend);
void sendToArduino(const String& cmd);
void pollArduinoSerial();

// 06_telemetry_api.ino
void sendTelemetryAndSyncConfig();
void processServerResponse(const String& payload);

// 07_cli_diagnostics.ino
void printStatusToSerial();
void handleSerialCli();

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(500);
  bootMs = millis();

  Serial.println("\n========================================================");
  Serial.println("  BANUAMANU SMART LAYER COOP - ESP32 CONTROLLER v2.0");
  Serial.println("========================================================");

  // 1. Konfigurasi Pin
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  pinMode(PIN_DHT, INPUT_PULLUP);
  pinMode(PIN_US_TRIG, OUTPUT);
  digitalWrite(PIN_US_TRIG, LOW);
  pinMode(PIN_US_ECHO, INPUT);
  pinMode(PIN_BTN_WIFI_RESET, INPUT_PULLUP);

#if USE_FLOAT_SWITCH
  pinMode(PIN_FLOAT_FULL, INPUT_PULLUP);
#endif

#if USE_ARDUINO_SLAVE
  // PERBAIKAN BUG v1.0: RX2 = D16, TX2 = D17!
  Serial2.begin(UART_BAUDRATE, SERIAL_8N1, PIN_UART_RX2, PIN_UART_TX2);
  Serial.printf("[UART2] Aktif pada RX=%d, TX=%d (%d bps)\n",
                PIN_UART_RX2, PIN_UART_TX2, UART_BAUDRATE);
#else
  pinMode(DIRECT_RELAY1_PIN, OUTPUT);
  pinMode(DIRECT_RELAY2_PIN, OUTPUT);
  pinMode(DIRECT_RELAY3_PIN, OUTPUT);
  pinMode(DIRECT_RELAY4_PIN, OUTPUT);
  act.arduinoOnline = true; // Mode Single-ESP32 tanpa Arduino Slave
  applyRelays(true);
#endif

  // 2. Muat konfigurasi dari NVS
  loadConfig();

  // 3. Inisialisasi Sensor
  dht.begin();
  ds1.begin(); ds1.setWaitForConversion(false);
  ds2.begin(); ds2.setWaitForConversion(false);
  ds3.begin(); ds3.setWaitForConversion(false);
  ds4.begin(); ds4.setWaitForConversion(false);

  Serial.printf("[DS18B20] Terdeteksi -> Z1:%d Z2:%d Z3:%d Z4:%d\n",
                ds1.getDeviceCount(), ds2.getDeviceCount(),
                ds3.getDeviceCount(), ds4.getDeviceCount());

  // 4. Pastikan semua relay OFF saat awal booting
  applyRelays(true);

  // 5. Koneksi Wi-Fi (dengan batas waktu agar tetap jalan Offline-First)
  setupWiFi();

  // 6. Sinkronisasi Waktu NTP untuk Lampu Fotoperiod
  if (WiFi.status() == WL_CONNECTED) {
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER_1, NTP_SERVER_2);
    Serial.println("[NTP] Menyelaraskan waktu jaringan...");
  }

  // 7. Aktifkan Hardware Task Watchdog (kompatibel Core ESP32 v2.x & v3.x)
  initWatchdog();

  // Mulai pembacaan DS18B20 pertama
  startDs18Conversion();
  Serial.println("[SISTEM] Siap beroperasi! Ketik 'STATUS' di Serial Monitor untuk diagnostik.");
}

// ============================================================================
// LOOP UTAMA (NON-BLOCKING)
// ============================================================================
void loop() {
  esp_task_wdt_reset();
  unsigned long now = millis();

  // 1. Baca respon UART dari Arduino & CLI Serial Monitor
  pollArduinoSerial();
  handleSerialCli();
  checkWiFiResetButton();

  // 2. Siklus Akuisisi Sensor (Tiap 3 detik, non-blocking untuk DS18B20)
  if (!dsConversionActive && (now - lastSensorCycleMs >= SENSOR_INTERVAL_MS)) {
    startDs18Conversion();
  }
  if (dsConversionActive && (now - dsRequestMs >= 800)) {
    dsConversionActive = false;
    lastSensorCycleMs = now;

    readDs18Results();
    readDhtSensor();
    readGasSensor();
    readUltrasonicSensor();
    computeMetrics();

    // Evaluasi kontrol otomatis (jalan terus walau Wi-Fi mati!)
    evaluateAutomation();
    applyRelays(false);
  }

  // 3. Heartbeat & Sinkronisasi Periodik ke Arduino Safety Controller (Tiap 5 detik)
#if USE_ARDUINO_SLAVE
  if (now - lastHeartbeatMs >= UART_HEARTBEAT_MS) {
    lastHeartbeatMs = now;
    applyRelays(true); // Kirim paket SET sekaligus bertindak sebagai Heartbeat
    if (now - act.lastArduinoPongMs > 20000UL) {
      act.arduinoOnline = false;
    }
  }
#endif

  // 4. Manajemen Reconnect Wi-Fi (Non-Blocking)
  if (WiFi.status() != WL_CONNECTED) {
    if (now - lastWifiRetryMs >= WIFI_RETRY_INTERVAL_MS) {
      lastWifiRetryMs = now;
      Serial.println("[WIFI] Terputus — mencoba menyambung ulang (kontrol lokal tetap aktif)...");
      WiFi.reconnect();
    }
  } else {
    // Cek status NTP
    if (!ntpSynced) {
      struct tm timeinfo;
      if (getLocalTime(&timeinfo, 50)) {
        ntpSynced = true;
        Serial.printf("[NTP] Sinkron: %02d:%02d:%02d\n",
                      timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
      }
    }

    // 5. Kirim Telemetri & Tarik Konfigurasi dari https://www.banuamanu.id/
    if (now - lastTelemetryMs >= TELEMETRY_INTERVAL_MS) {
      lastTelemetryMs = now;
      sendTelemetryAndSyncConfig();
    }
  }
}
