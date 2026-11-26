/*
  ElectroHeart - 3 channel Bluetooth Classic SPP firmware
  Board: original ESP32 / ESP32-WROOM (NOT ESP32-S3/C3/S2)
  Sensor analog outputs: GPIO34, GPIO35, GPIO32 (ADC1)
  Bluetooth name: ESP32-HEART
  Binary frame: A5 5A | sequence uint16 LE | ADC1 uint16 LE | ADC2 uint16 LE | ADC3 uint16 LE
  No Serial.print/debug text is sent over Bluetooth.
*/
#include "BluetoothSerial.h"
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Bluetooth Classic is not enabled for this target."
#endif
#if !defined(CONFIG_BT_SPP_ENABLED)
#error "Bluetooth SPP is unavailable. Select an original ESP32 board, not ESP32-S3."
#endif
BluetoothSerial SerialBT;
static const uint8_t PIN_CH1=34, PIN_CH2=35, PIN_CH3=32;
static const uint32_t SAMPLE_RATE_HZ=4000;
static const uint32_t SAMPLE_PERIOD_US=1000000UL/SAMPLE_RATE_HZ;
static uint16_t sequenceNumber=0;
static uint32_t nextSampleUs=0;
static inline void put16le(uint8_t *p,uint16_t v){p[0]=(uint8_t)(v&0xFF);p[1]=(uint8_t)(v>>8);}
void setup(){
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_CH1,ADC_11db);
  analogSetPinAttenuation(PIN_CH2,ADC_11db);
  analogSetPinAttenuation(PIN_CH3,ADC_11db);
  pinMode(PIN_CH1,INPUT);pinMode(PIN_CH2,INPUT);pinMode(PIN_CH3,INPUT);
  if(!SerialBT.begin("ESP32-HEART")){Serial.println("Bluetooth SPP startup failed.");while(true)delay(1000);}
  Serial.println("ElectroHeart Classic SPP ready: ESP32-HEART");
  nextSampleUs=micros();
}
void loop(){
  const uint32_t now=micros();
  if((int32_t)(now-nextSampleUs)<0)return;
  nextSampleUs+=SAMPLE_PERIOD_US;
  const uint16_t a=(uint16_t)analogRead(PIN_CH1);
  const uint16_t b=(uint16_t)analogRead(PIN_CH2);
  const uint16_t c=(uint16_t)analogRead(PIN_CH3);
  uint8_t frame[10]={0xA5,0x5A};
  put16le(&frame[2],sequenceNumber++);
  put16le(&frame[4],a);put16le(&frame[6],b);put16le(&frame[8],c);
  if(SerialBT.hasClient())SerialBT.write(frame,sizeof(frame));
}