/*
 * ============================================================================
 * MODUL 05 - FLEXIBLE RELAY SWAP + POLARITAS INVERT + UART2 TX QUEUE (v5.0)
 * ============================================================================
 * Pin FIX sesuai Esp32_1.ino: RX2 = D17, TX2 = D16 (9600 bps)
 * Upgrade v5.0:
 *   1. Flexible Relay Channel Mapping: fungsi Embun/Kipas/Pompa/Lampu dipetakan
 *      real-time ke saluran fisik R1..R4 sesuai cfg.chMist/chFan/chWater/chLight.
 *   2. Per-Channel Polarity Invert (invR1..invR4): jika ada channel relay fisik
 *      yang bekerja terbalik (nyala saat harusnya mati / terpasang di NC), aktifkan
 *      Invert untuk channel tersebut dari Web HP tanpa bongkar kabel!
 *   3. Non-Blocking TX Queue dengan jeda 40 ms (anti-drop perintah ke Uno!).
 * ============================================================================
 */

#if USE_ARDUINO_SLAVE
static const uint8_t UART_Q_CAP = 16;
static char          sTxQ[UART_Q_CAP][20];
static uint8_t       sTxHead    = 0;
static uint8_t       sTxTail    = 0;
static uint8_t       sTxCount   = 0;
static unsigned long sLastTxMs  = 0;

static void enqueueUartCmd(const char* cmd) {
  if (sTxCount >= UART_Q_CAP) {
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
  static bool prevOut[4]  = {false, false, false, false};
  static bool initialized = false;

  bool rMist, rFan, rWater, rLight;
  uint8_t chM, chF, chW, chL;
  bool inv[4];

  xSemaphoreTake(xStateMutex, portMAX_DELAY);
  rMist  = act.r1Mist;
  rFan   = act.r2Fan;
  rWater = act.r3Water;
  rLight = act.r4Light;
  chM    = cfg.chMist;
  chF    = cfg.chFan;
  chW    = cfg.chWater;
  chL    = cfg.chLight;
  inv[0] = cfg.invR1;
  inv[1] = cfg.invR2;
  inv[2] = cfg.invR3;
  inv[3] = cfg.invR4;
  xSemaphoreGive(xStateMutex);

  // 1. Petakan fungsi logis ke saluran fisik R1..R4
  bool phys[4] = {false, false, false, false};
  if (chM >= 1 && chM <= 4) phys[chM - 1] = rMist;
  if (chF >= 1 && chF <= 4) phys[chF - 1] = rFan;
  if (chW >= 1 && chW <= 4) phys[chW - 1] = rWater;
  if (chL >= 1 && chL <= 4) phys[chL - 1] = rLight;

  // 2. Terapkan polaritas invert per-channel fisik (solusi relay nyala terbalik!)
  bool outSig[4];
  for (int i = 0; i < 4; i++) {
    outSig[i] = inv[i] ? !phys[i] : phys[i];
  }

  bool anyChanged = !initialized;
  for (int i = 0; i < 4; i++) {
    if (outSig[i] != prevOut[i]) anyChanged = true;
  }
  if (!anyChanged && !forceSend) return;

#if USE_ARDUINO_SLAVE
  #if UART_USE_ATOMIC_PROTOCOL
    char cmd[20];
    snprintf(cmd, sizeof(cmd), "SET:%d,%d,%d,%d",
             outSig[0] ? 1 : 0, outSig[1] ? 1 : 0, outSig[2] ? 1 : 0, outSig[3] ? 1 : 0);
    enqueueUartCmd(cmd);
  #else
    for (int i = 0; i < 4; i++) {
      if (forceSend || !initialized || outSig[i] != prevOut[i]) {
        char cmd[8];
        snprintf(cmd, sizeof(cmd), "R%d:%d", i + 1, outSig[i] ? 1 : 0);
        enqueueUartCmd(cmd);
      }
    }
  #endif
#else
  const int directPins[4] = {
    DIRECT_RELAY1_PIN, DIRECT_RELAY2_PIN, DIRECT_RELAY3_PIN, DIRECT_RELAY4_PIN
  };
  for (int i = 0; i < 4; i++) {
    digitalWrite(directPins[i], (DIRECT_RELAY_ACTIVE_LOW ? !outSig[i] : outSig[i]) ? HIGH : LOW);
  }
#endif

  for (int i = 0; i < 4; i++) prevOut[i] = outSig[i];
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
