/*
  ElectroHeart - 3-channel ESP32 heart-sound acquisition
  Board: ORIGINAL ESP32 / ESP32-WROOM (Classic Bluetooth SPP supported)
  Sensors: CH1 GPIO34, CH2 GPIO35, CH3 GPIO32
  USB Serial (115200): readable ADC diagnostics for Arduino Serial Monitor
  Bluetooth SPP: binary 10-byte frames:
    A5 5A | sequence uint16 LE | CH1 uint16 LE | CH2 uint16 LE | CH3 uint16 LE
  IMPORTANT: Do not print text to SerialBT; Bluetooth carries binary frames only.
*/
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Bluetooth is disabled. Select an original ESP32 board, e.g. ESP32 Dev Module."
#endif
#if !defined(CONFIG_BT_SPP_ENABLED)
#error "Bluetooth Classic SPP is unavailable on this board. Use original ESP32, not ESP32-S3/C3/S2."
#endif

BluetoothSerial SerialBT;

static const uint8_t PIN_CH1 = 34;
static const uint8_t PIN_CH2 = 35;
static const uint8_t PIN_CH3 = 32;
static const uint32_t SAMPLE_RATE_HZ = 1000;
static const uint32_t SAMPLE_PERIOD_US = 1000000UL / SAMPLE_RATE_HZ;
static const char BT_NAME[] = "ESP32-ElectroHeart";

uint16_t sequenceNumber = 0;
uint32_t nextSampleUs = 0;
uint32_t lastUsbPrintMs = 0;
bool previousClientState = false;

static inline void put16le(uint8_t *p, uint16_t value) {
  p[0] = (uint8_t)(value & 0xFF);
  p[1] = (uint8_t)(value >> 8);
}

void setup() {
  Serial.begin(115200);
  delay(800);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_CH1, ADC_11db);
  analogSetPinAttenuation(PIN_CH2, ADC_11db);
  analogSetPinAttenuation(PIN_CH3, ADC_11db);
  pinMode(PIN_CH1, INPUT);
  pinMode(PIN_CH2, INPUT);
  pinMode(PIN_CH3, INPUT);

  Serial.println();
  Serial.println("================================");
  Serial.println("ElectroHeart starting...");
  Serial.println("USB diagnostic baud: 115200");
  Serial.println("ADC pins: CH1=GPIO34 CH2=GPIO35 CH3=GPIO32");
  Serial.println("================================");

  if (!SerialBT.begin(BT_NAME)) {
    Serial.println("ERROR: Bluetooth SPP startup failed.");
    while (true) delay(1000);
  }

  nextSampleUs = micros();
  Serial.print("Bluetooth ready. Device name: ");
  Serial.println(BT_NAME);
  Serial.println("Waiting for Bluetooth client...");
  Serial.println("USB ADC readings will appear every 500 ms.");
}

void loop() {
  uint32_t nowUs = micros();
  if ((int32_t)(nowUs - nextSampleUs) < 0) return;
  nextSampleUs += SAMPLE_PERIOD_US;
  if ((int32_t)(nowUs - nextSampleUs) > (int32_t)SAMPLE_PERIOD_US) {
    nextSampleUs = nowUs + SAMPLE_PERIOD_US;
  }

  // Always sample all sensors, even when Bluetooth is not connected.
  uint16_t ch1 = (uint16_t)analogRead(PIN_CH1);
  uint16_t ch2 = (uint16_t)analogRead(PIN_CH2);
  uint16_t ch3 = (uint16_t)analogRead(PIN_CH3);

  bool connected = SerialBT.hasClient();
  if (connected != previousClientState) {
    previousClientState = connected;
    Serial.println(connected ? "SPP CLIENT CONNECTED: sending binary ADC frames." :
                              "SPP CLIENT DISCONNECTED: waiting.");
  }

  // USB Serial is text diagnostics only. Never send the binary frame to USB Serial.
  if (millis() - lastUsbPrintMs >= 500) {
    lastUsbPrintMs = millis();
    Serial.printf("ADC | CH1=%u | CH2=%u | CH3=%u | BT=%s\n",
                  ch1, ch2, ch3, connected ? "CONNECTED" : "WAITING");
  }

  if (connected) {
    uint8_t packet[10] = {0xA5, 0x5A, 0, 0, 0, 0, 0, 0, 0, 0};
    put16le(&packet[2], sequenceNumber++);
    put16le(&packet[4], ch1);
    put16le(&packet[6], ch2);
    put16le(&packet[8], ch3);
    SerialBT.write(packet, sizeof(packet));
  }
}
