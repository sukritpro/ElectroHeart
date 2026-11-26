/*
  ElectroHeart - 3 Channel Heart Sound Monitor
  Board: ORIGINAL ESP32 / ESP32-WROOM (ESP32 Dev Module)
  Sensors: CH1 GPIO34, CH2 GPIO35, CH3 GPIO32
  USB Serial Monitor: readable diagnostics at 115200 baud
  Bluetooth Classic SPP device: ESP32-ElectroHeart

  Bluetooth binary frame (10 bytes):
  A5 5A | sequence uint16 LE | CH1 uint16 LE | CH2 uint16 LE | CH3 uint16 LE

  Do not print text to SerialBT. USB Serial and Bluetooth are separate streams.
*/
#include <Arduino.h>
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Bluetooth Classic is disabled. Select an original ESP32 board."
#endif
#if !defined(CONFIG_BT_SPP_ENABLED)
#error "Bluetooth Classic SPP is unsupported on this board. Use ESP32-WROOM, not ESP32-S3/C3/S2."
#endif

BluetoothSerial SerialBT;

static const uint8_t CH1_PIN = 34;
static const uint8_t CH2_PIN = 35;
static const uint8_t CH3_PIN = 32;
static const uint32_t SAMPLE_RATE_HZ = 1000;
static const uint32_t SAMPLE_INTERVAL_US = 1000000UL / SAMPLE_RATE_HZ;
static const char DEVICE_NAME[] = "ESP32-ElectroHeart";

static uint16_t sequenceNumber = 0;
static uint32_t nextSampleUs = 0;
static uint32_t lastDiagnosticMs = 0;
static bool previousClientState = false;

static void put16LE(uint8_t *p, uint16_t value) {
  p[0] = (uint8_t)(value & 0xFF);
  p[1] = (uint8_t)(value >> 8);
}

void setup() {
  Serial.begin(115200);
  delay(800);

  analogReadResolution(12);
  analogSetPinAttenuation(CH1_PIN, ADC_11db);
  analogSetPinAttenuation(CH2_PIN, ADC_11db);
  analogSetPinAttenuation(CH3_PIN, ADC_11db);
  pinMode(CH1_PIN, INPUT);
  pinMode(CH2_PIN, INPUT);
  pinMode(CH3_PIN, INPUT);

  Serial.println();
  Serial.println("======================================");
  Serial.println("       ELECTROHEART 3-CHANNEL");
  Serial.println("======================================");
  Serial.println("USB Serial diagnostics: 115200 baud");
  Serial.println("CH1=GPIO34 | CH2=GPIO35 | CH3=GPIO32");
  Serial.println("ADC resolution: 12-bit (0..4095)");

  if (!SerialBT.begin(DEVICE_NAME)) {
    Serial.println("ERROR: Bluetooth Classic SPP startup failed.");
    while (true) delay(1000);
  }

  nextSampleUs = micros();
  Serial.print("Bluetooth ready. Device name: ");
  Serial.println(DEVICE_NAME);
  Serial.println("Waiting for Bluetooth client...");
}

void loop() {
  const uint32_t nowUs = micros();
  if ((int32_t)(nowUs - nextSampleUs) < 0) return;

  nextSampleUs += SAMPLE_INTERVAL_US;
  if ((int32_t)(nowUs - nextSampleUs) > (int32_t)SAMPLE_INTERVAL_US) {
    nextSampleUs = nowUs + SAMPLE_INTERVAL_US;
  }

  // Read all sensors continuously, whether Bluetooth is connected or not.
  const uint16_t ch1 = (uint16_t)analogRead(CH1_PIN);
  const uint16_t ch2 = (uint16_t)analogRead(CH2_PIN);
  const uint16_t ch3 = (uint16_t)analogRead(CH3_PIN);

  const bool connected = SerialBT.hasClient();
  if (connected != previousClientState) {
    previousClientState = connected;
    Serial.println(connected
      ? "SPP CLIENT CONNECTED: streaming ADC data."
      : "SPP CLIENT DISCONNECTED: waiting.");
  }

  // USB serial gets plain text only, never the binary Bluetooth packet.
  if (millis() - lastDiagnosticMs >= 500) {
    lastDiagnosticMs = millis();
    Serial.printf("ADC | CH1=%u | CH2=%u | CH3=%u | BT=%s\n",
      ch1, ch2, ch3, connected ? "CONNECTED" : "WAITING");
  }

  // Bluetooth SPP gets the 10-byte binary frame expected by the dashboard.
  if (connected) {
    uint8_t frame[10] = {0xA5, 0x5A, 0, 0, 0, 0, 0, 0, 0, 0};
    put16LE(&frame[2], sequenceNumber++);
    put16LE(&frame[4], ch1);
    put16LE(&frame[6], ch2);
    put16LE(&frame[8], ch3);
    SerialBT.write(frame, sizeof(frame));
  }
}
