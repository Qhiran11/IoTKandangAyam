/*
 * ============================================================================
 * MODUL 05 - FLEXIBLE RELAY MAPPING & NON-BLOCKING UART2 TX QUEUE (v4.1)
 * ============================================================================
 * Pin FIX sesuai Esp32_1.ino: RX2 = D17, TX2 = D16 (9600 bps)
 * Upgrade v4.1:
 *   1. Flexible Relay Channel Mapping: fungsi Mist/Kipas/Pompa/Lampu dipetakan
 *      secara dinamis ke saluran fisik R1..R4 sesuai cfg.chMist/chFan/chWater/chLight!
 *   2. Non-Blocking TX Queue: 0 ms delay() blocking! Perintah dikirim bertahap
 *      dengan jeda UART_TX_SPACING_MS (25 ms) oleh serviceUartTxQueue().
 * ============================================================================
 */

#if USE_ARDUINO_SLAVE
static const uint8_t UART_Q_CAP = 12;
static char          sTxQ[UART_Q_CAP][20];
static uint8_t       sTxHead    = 0;
static uint8_t       sTxTail    = 0;
static uint8_t       sTxCount   = 0;
static unsigned long sLastTxMs  = 0;

static void enqueueUartCmd(const char* cmd) {
  if (sTxCount >= UART_Q_CAP) {
    // Jika penuh, buang elemen terlama agar status terbaru selalu diprioritaskan
    sTxHead = (uint8_t)((sTxHead + 1) % UART_Q_CAP);
    sTxCount--;
  }
  strncpy(sTxQ[sTxTail], cmd, sizeof(sTxQ[0]) - 1);
  sTxQ[sTxTail][sizeof(sTxQ[0]) - 1] = '\0';
  sTxTail = (uint8_t)((sTxTail + 1) % UART_Q_CAP);
  sTxCount++;
}
#endif

void applyRelays(bool forceSend) {
  static bool prevPhys[4] = {false, false, false, false};
  static bool initialized = false;

  bool rMist, rFan, rWater, rLight;
  uint8_t chM, chF, chW, chL;

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  rMist  = act.r1Mist;
  rFan   = act.r2Fan;
  rWater = act.r3Water;
  rLight = act.r4Light;
  chM    = cfg.chMist;
  chF    = cfg.chFan;
  chW    = cfg.chWater;
  chL    = cfg.chLight;
  xSemaphoreGive(xStateMutex);

  // Petakan fungsi logis ke saluran fisik R1..R4 (index 0..3)
  bool phys[4] = {false, false, false, false};
  if (chM >= 1 && chM <= 4) phys[chM - 1] = rMist;
  if (chF >= 1 && chF <= 4) phys[chF - 1] = rFan;
  if (chW >= 1 && chW <= 4) phys[chW - 1] = rWater;
  if (chL >= 1 && chL <= 4) phys[chL - 1] = rLight;

  bool anyChanged = !initialized;
  for (int i = 0; i < 4; i++) {
    if (phys[i] != prevPhys[i]) anyChanged = true;
  }
  if (!anyChanged && !forceSend) return;

#if USE_ARDUINO_SLAVE
  #if UART_USE_ATOMIC_PROTOCOL
    char cmd[20];
    snprintf(cmd, sizeof(cmd), "SET:%d,%d,%d,%d",
             phys[0] ? 1 : 0, phys[1] ? 1 : 0, phys[2] ? 1 : 0, phys[3] ? 1 : 0);
    enqueueUartCmd(cmd);
  #else
    for (int i = 0; i < 4; i++) {
      if (forceSend || !initialized || phys[i] != prevPhys[i]) {
        char cmd[8];
        snprintf(cmd, sizeof(cmd), "R%d:%d", i + 1, phys[i] ? 1 : 0);
        enqueueUartCmd(cmd);
      }
    }
  #endif
#else
  const int directPins[4] = {
    DIRECT_RELAY1_PIN, DIRECT_RELAY2_PIN, DIRECT_RELAY3_PIN, DIRECT_RELAY4_PIN
  };
  for (int i = 0; i < 4; i++) {
    digitalWrite(directPins[i], (DIRECT_RELAY_ACTIVE_LOW ? !phys[i] : phys[i]) ? HIGH : LOW);
  }
#endif

  for (int i = 0; i < 4; i++) prevPhys[i] = phys[i];
  initialized = true;
}

void serviceUartTxQueue() {
#if USE_ARDUINO_SLAVE
  if (sTxCount == 0) return;
  unsigned long now = millis();
  if (sLastTxMs != 0 && (now - sLastTxMs < UART_TX_SPACING_MS)) return;

  Serial2.println(sTxQ[sTxHead]);
  sTxHead   = (uint8_t)((sTxHead + 1) % UART_Q_CAP);
  sTxCount--;
  sLastTxMs = now;
#endif
}

void pollArduinoSerial() {
#if USE_ARDUINO_SLAVE
  static char    rxBuf[96];
  static uint8_t rxIdx = 0;

  while (Serial2.available() > 0) {
    char c = (char)Serial2.read();
    if (c == '\r') continue;
    if (c == '\n') {
      rxBuf[rxIdx] = '\0';
      if (rxIdx > 0) {
        xSemaphoreTake(xStateMutex, portMAX_DELAY);
        act.arduinoOnline     = true;
        act.lastArduinoPongMs = millis();
        xSemaphoreGive(xStateMutex);

        if (strncmp(rxBuf, "ERR:", 4) == 0 || strncmp(rxBuf, "SAFETY:", 7) == 0) {
          DBG_PRINTF("[ARDUINO][ALERT] %s\n", rxBuf);
        }
      }
      rxIdx = 0;
    } else if (rxIdx < sizeof(rxBuf) - 1) {
      rxBuf[rxIdx++] = c;
    } else {
      rxIdx = 0;
    }
  }
#endif
}
