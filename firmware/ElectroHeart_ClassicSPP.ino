/*
  ElectroHeart - 3-channel Bluetooth Classic SPP firmware
  Board: ORIGINAL ESP32 / ESP32-WROOM (not ESP32-S3/C3/S2)
  Analog inputs: GPIO34, GPIO35, GPIO32
  Bluetooth device name: ESP32-ElectroHeart
  Binary packet (10 bytes):
    A5 5A | sequence uint16 LE | CH1 uint16 LE | CH2 uint16 LE | CH3 uint16 LE
  Bluetooth stream is binary only. USB Serial is diagnostics only.
*/
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Bluetooth Classic is not enabled. Select original ESP32 Dev Module."
#endif
#if !defined(CONFIG_BT_SPP_ENABLED)
#error "Bluetooth SPP unavailable. This board/core does not support Classic SPP."
#endif

BluetoothSerial SerialBT;

static constexpr uint8_t PIN_CH1 = 34;
static constexpr uint8_t PIN_CH2 = 35;
static constexpr uint8_t PIN_CH3 = 32;
static constexpr uint32_t SAMPLE_RATE_HZ = 1000;
static constexpr uint32_t SAMPLE_PERIOD_US = 1000000UL / SAMPLE_RATE_HZ;
static constexpr char BT_NAME[] = "ESP32-ElectroHeart";

static uint16_t sequenceNumber = 0;
static uint32_t nextSampleUs = 0;
static bool previousClientState = false;
static uint32_t lastDiagnosticMs = 0;

static inline void put16le(uint8_t *p, uint16_t value) {
  p[0] = (uint8_t)(value & 0xFF);
  p[1] = (uint8_t)(value >> 8);
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_CH1, ADC_11db);
  analogSetPinAttenuation(PIN_CH2, ADC_11db);
  analogSetPinAttenuation(PIN_CH3, ADC_11db);
  pinMode(PIN_CH1, INPUT);
  pinMode(PIN_CH2, INPUT);
  pinMode(PIN_CH3, INPUT);

  if (!SerialBT.begin(BT_NAME)) {
    Serial.println("ERROR: Bluetooth Classic SPP startup failed.");
    while (true) delay(1000);
  }

  nextSampleUs = micros();
  Serial.println();
  Serial.println("ElectroHeart firmware ready.");
  Serial.printf("Bluetooth name: %s\n", BT_NAME);
  Serial.println("Protocol: 10-byte A5 5A + sequence + 3 ADC values");
  Serial.println("Sample rate: 1000 samples/second/channel");
  Serial.println("USB Serial is diagnostics only; binary data goes to Bluetooth.");
}

void loop() {
  const uint32_t nowUs = micros();
  if ((int32_t)(nowUs - nextSampleUs) < 0) {
    const bool connected = SerialBT.hasClient();
    if (connected != previousClientState) {
      previousClientState = connected;
      Serial.println(connected ? "SPP CLIENT CONNECTED: streaming ADC data." :
                                "SPP CLIENT DISCONNECTED: waiting.");
    }
    return;
  }
  nextSampleUs += SAMPLE_PERIOD_US;
  if ((int32_t)(nowUs - nextSampleUs) > (int32_t)SAMPLE_PERIOD_US) {
    nextSampleUs = nowUs + SAMPLE_PERIOD_US;
  }

  const bool connected = SerialBT.hasClient();
  if (connected != previousClientState) {
    previousClientState = connected;
    Serial.println(connected ? "SPP CLIENT CONNECTED: streaming ADC data." :
                              "SPP CLIENT DISCONNECTED: waiting.");
  }

  if (!connected) return;

  const uint16_t ch1 = (uint16_t)analogRead(PIN_CH1);
  const uint16_t ch2 = (uint16_t)analogRead(PIN_CH2);
  const uint16_t ch3 = (uint16_t)analogRead(PIN_CH3);

  uint8_t packet[10] = {0xA5, 0x5A, 0, 0, 0, 0, 0, 0, 0, 0};
  put16le(&packet[2], sequenceNumber++);
  put16le(&packet[4], ch1);
  put16le(&packet[6], ch2);
  put16le(&packet[8], ch3);
  SerialBT.write(packet, sizeof(packet));

  if (millis() - lastDiagnosticMs >= 2000) {
    lastDiagnosticMs = millis();
    Serial.printf("BT streaming | CH1=%u CH2=%u CH3=%u\n", ch1, ch2, ch3);
  }
}
