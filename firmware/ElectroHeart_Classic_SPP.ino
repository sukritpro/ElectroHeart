/*
  ElectroHeart - 3-channel heart-sound acquisition
  Hardware: original ESP32 / ESP32-WROOM (Bluetooth Classic SPP supported)
  Analog inputs: GPIO34, GPIO35, GPIO32
  Bluetooth device name: ESP32-HEART
  Binary frame (8 bytes): A5 5A + CH1 uint16 LE + CH2 uint16 LE + CH3 uint16 LE

  IMPORTANT:
  - This is acquisition firmware, not a clinically validated diagnostic device.
  - Use analog outputs from the sensor modules. Do not connect 5V signals to ESP32 ADC pins.
  - KY-037/KY-038 modules may need analog gain/bias conditioning for clean heart sounds.
*/

#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Bluetooth Classic is not enabled. Select an original ESP32 board (e.g. ESP32 Dev Module), not ESP32-S3/C3."
#endif

BluetoothSerial SerialBT;

static const uint8_t PIN_CH1 = 34;
static const uint8_t PIN_CH2 = 35;
static const uint8_t PIN_CH3 = 32;
static const uint32_t SAMPLE_RATE_HZ = 1000;
static const uint32_t SAMPLE_PERIOD_US = 1000000UL / SAMPLE_RATE_HZ;
static const char* BT_NAME = "ESP32-HEART";

uint32_t nextSampleUs = 0;
uint32_t droppedSamples = 0;

static inline void sendU16LE(uint16_t value) {
  uint8_t bytes[2] = {
    (uint8_t)(value & 0xFF),
    (uint8_t)((value >> 8) & 0xFF)
  };
  SerialBT.write(bytes, sizeof(bytes));
}

void setup() {
  Serial.begin(115200); // USB diagnostics only; never mix text into Bluetooth stream.
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_CH1, ADC_11db);
  analogSetPinAttenuation(PIN_CH2, ADC_11db);
  analogSetPinAttenuation(PIN_CH3, ADC_11db);

  SerialBT.begin(BT_NAME);
  nextSampleUs = micros();

  Serial.println();
  Serial.println("ElectroHeart ready.");
  Serial.print("Bluetooth Classic SPP name: ");
  Serial.println(BT_NAME);
  Serial.println("Frame: A5 5A + 3 x uint16 little-endian");
  Serial.println("Sample rate: 1000 Hz");
}

void loop() {
  const uint32_t now = micros();
  if ((int32_t)(now - nextSampleUs) < 0) return;

  nextSampleUs += SAMPLE_PERIOD_US;
  if ((int32_t)(now - nextSampleUs) > (int32_t)SAMPLE_PERIOD_US) {
    // Recover schedule after a long stall rather than emitting a burst of stale samples.
    nextSampleUs = now + SAMPLE_PERIOD_US;
    droppedSamples++;
  }

  if (!SerialBT.hasClient()) return;

  const uint16_t ch1 = (uint16_t)analogRead(PIN_CH1);
  const uint16_t ch2 = (uint16_t)analogRead(PIN_CH2);
  const uint16_t ch3 = (uint16_t)analogRead(PIN_CH3);

  const uint8_t header[2] = {0xA5, 0x5A};
  SerialBT.write(header, sizeof(header));
  sendU16LE(ch1);
  sendU16LE(ch2);
  sendU16LE(ch3);
}
