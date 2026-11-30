/*
  ESP32 LoRa Zero - basic LoRa example
  ------------------------------------
  - Prints board info (chip, flash, PSRAM) over native USB.
  - Sends a LoRa packet every TX_INTERVAL_MS and when BOOT (GPIO0) is pressed.
  - Listens between transmissions and prints received packets with RSSI / SNR.

  Flash the same sketch on two boards to get a simple link test.

  Arduino IDE (ESP32 core 3.x):
    Board            : ESP32S3 Dev Module
    USB CDC On Boot  : Enabled
    Flash Size       : 16MB (128Mb)
    PSRAM            : match the fitted ESP32-S3 variant (OPI PSRAM for S3R8, Disabled otherwise)

  Library: RadioLib (Jan Gromes) - install from Library Manager.

  Use only the frequency and power allowed in your region.
*/

#include <RadioLib.h>
#include <SPI.h>

// ============================ CONFIGURATION ============================
// Radio parameters
#define LORA_FREQ_MHZ      915.0     // 915.0 (US915/AU915) or 868.0 (EU868)
#define LORA_BW_KHZ        125.0
#define LORA_SF            9
#define LORA_CR            7         // 4/7
#define LORA_SYNC_WORD     RADIOLIB_SX126X_SYNC_WORD_PRIVATE
#define LORA_TX_POWER_DBM  14        // up to 22 (check local regulations)
#define LORA_PREAMBLE      8
#define LORA_TCXO_VOLTAGE  1.8       // TCXO supply driven by DIO3 - check the Y1 datasheet

// Application
#define NODE_NAME          "LoRaZero-A"   // change on the second board
#define TX_INTERVAL_MS     10000
#define SERIAL_BAUD        115200
// =======================================================================

// ESP32 LoRa Zero pinout (ESP32-S3 <-> SX1262)
#define PIN_LORA_NSS   8
#define PIN_LORA_SCK   9
#define PIN_LORA_MOSI  10
#define PIN_LORA_MISO  11
#define PIN_LORA_RST   12
#define PIN_LORA_BUSY  13
#define PIN_LORA_DIO1  14
#define PIN_BOOT_BTN   0

SPIClass loraSPI(FSPI);
SX1262 radio = new Module(PIN_LORA_NSS, PIN_LORA_DIO1, PIN_LORA_RST, PIN_LORA_BUSY, loraSPI);

volatile bool rxFlag = false;
uint32_t txCounter = 0;
uint32_t lastTx = 0;

void IRAM_ATTR onDio1() {
  rxFlag = true;
}

void printBoardInfo() {
  Serial.println();
  Serial.println("=== ESP32 LoRa Zero ===");
  Serial.printf("Chip      : %s rev %d, %d cores @ %lu MHz\n",
                ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Flash     : %lu MB\n", ESP.getFlashChipSize() / (1024UL * 1024UL));
  if (psramFound()) {
    Serial.printf("PSRAM     : %lu KB\n", ESP.getPsramSize() / 1024UL);
  } else {
    Serial.println("PSRAM     : not found / disabled");
  }
  Serial.printf("MAC       : %012llX\n", ESP.getEfuseMac());
  Serial.printf("Node name : %s\n", NODE_NAME);
}

void radioFail(const char *what, int16_t state) {
  Serial.printf("[SX1262] %s failed, code %d\n", what, state);
  Serial.println("         Check TCXO voltage (LORA_TCXO_VOLTAGE) and SPI pins.");
  while (true) { delay(1000); }
}

void startRx() {
  int16_t state = radio.startReceive();
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("[SX1262] startReceive failed, code %d\n", state);
  }
}

void sendPacket(const char *reason) {
  char msg[64];
  snprintf(msg, sizeof(msg), "%s #%lu", NODE_NAME, (unsigned long)txCounter++);

  Serial.printf("[TX] (%s) \"%s\" ... ", reason, msg);
  uint32_t t0 = millis();
  int16_t state = radio.transmit(msg);
  uint32_t dt = millis() - t0;

  if (state == RADIOLIB_ERR_NONE) {
    Serial.printf("OK, %lu ms on air\n", (unsigned long)dt);
  } else {
    Serial.printf("failed, code %d\n", state);
  }
  lastTx = millis();
  rxFlag = false;   // DIO1 also fired on TxDone: discard it
  startRx();        // back to listening
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000) { delay(10); }   // wait for USB CDC (max 3 s)

  pinMode(PIN_BOOT_BTN, INPUT_PULLUP);
  printBoardInfo();

  loraSPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_NSS);

  Serial.print("[SX1262] Init ... ");
  int16_t state = radio.begin(LORA_FREQ_MHZ, LORA_BW_KHZ, LORA_SF, LORA_CR, LORA_SYNC_WORD,
                              LORA_TX_POWER_DBM, LORA_PREAMBLE, LORA_TCXO_VOLTAGE,
                              false);   // false = use internal DC-DC (L1 is fitted)
  if (state != RADIOLIB_ERR_NONE) radioFail("begin", state);
  Serial.println("OK");

  // DIO2 drives the BGS12WN6 RF switch (high = TX)
  state = radio.setDio2AsRfSwitch(true);
  if (state != RADIOLIB_ERR_NONE) radioFail("setDio2AsRfSwitch", state);

  // PA over-current protection: 140 mA covers +22 dBm operation
  radio.setCurrentLimit(140.0);

  radio.setPacketReceivedAction(onDio1);
  Serial.printf("[SX1262] %.1f MHz, BW %.0f kHz, SF%d, CR 4/%d, %d dBm\n",
                LORA_FREQ_MHZ, LORA_BW_KHZ, LORA_SF, LORA_CR, LORA_TX_POWER_DBM);
  Serial.println("Press BOOT to send a packet now.");

  startRx();
  lastTx = millis();
}

void loop() {
  // ---- received packet
  if (rxFlag) {
    rxFlag = false;
    String data;
    int16_t state = radio.readData(data);
    if (state == RADIOLIB_ERR_NONE) {
      Serial.printf("[RX] \"%s\"  RSSI %.1f dBm  SNR %.1f dB  FreqErr %.0f Hz\n",
                    data.c_str(), radio.getRSSI(), radio.getSNR(), radio.getFrequencyError());
    } else if (state == RADIOLIB_ERR_CRC_MISMATCH) {
      Serial.println("[RX] CRC error");
    } else {
      Serial.printf("[RX] failed, code %d\n", state);
    }
    startRx();
  }

  // ---- BOOT button (active low, simple debounce)
  static bool lastBtn = HIGH;
  bool btn = digitalRead(PIN_BOOT_BTN);
  if (lastBtn == HIGH && btn == LOW) {
    delay(30);
    if (digitalRead(PIN_BOOT_BTN) == LOW) sendPacket("button");
  }
  lastBtn = btn;

  // ---- periodic beacon
  if (millis() - lastTx >= TX_INTERVAL_MS) {
    sendPacket("periodic");
  }
}
