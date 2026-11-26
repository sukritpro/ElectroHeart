/* ElectroHeart: 3-channel Bluetooth Classic SPP. Original ESP32/ESP32-WROOM only; not S3/C3/S2.
   AO pins: GPIO34, GPIO35, GPIO32. Frame: A5 5A + seq uint16 LE + 3 ADC uint16 LE = 10 bytes.
   Bluetooth device: ESP32-HEART. Bluetooth stream contains binary only. */
#include "BluetoothSerial.h"
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Bluetooth Classic is not enabled for this target."
#endif
#if !defined(CONFIG_BT_SPP_ENABLED)
#error "Bluetooth SPP unavailable: select original ESP32 Dev Module, not ESP32-S3."
#endif
BluetoothSerial SerialBT;
static const uint8_t PIN_CH1=34,PIN_CH2=35,PIN_CH3=32;
static const uint32_t SAMPLE_RATE_HZ=4000,SAMPLE_PERIOD_US=1000000UL/SAMPLE_RATE_HZ;
static uint16_t sequenceNumber=0;
static uint32_t nextSampleUs=0;
static inline void put16le(uint8_t*p,uint16_t v){p[0]=(uint8_t)(v&0xFF);p[1]=(uint8_t)(v>>8);}
void setup(){Serial.begin(115200);analogReadResolution(12);analogSetPinAttenuation(PIN_CH1,ADC_11db);analogSetPinAttenuation(PIN_CH2,ADC_11db);analogSetPinAttenuation(PIN_CH3,ADC_11db);pinMode(PIN_CH1,INPUT);pinMode(PIN_CH2,INPUT);pinMode(PIN_CH3,INPUT);if(!SerialBT.begin("ESP32-HEART")){Serial.println("Bluetooth SPP startup failed.");while(true)delay(1000);}Serial.println("ElectroHeart Classic SPP ready: ESP32-HEART");nextSampleUs=micros();}
void loop(){uint32_t now=micros();if((int32_t)(now-nextSampleUs)<0)return;nextSampleUs+=SAMPLE_PERIOD_US;uint16_t a=analogRead(PIN_CH1),b=analogRead(PIN_CH2),c=analogRead(PIN_CH3);uint8_t frame[10]={0xA5,0x5A};put16le(&frame[2],sequenceNumber++);put16le(&frame[4],a);put16le(&frame[6],b);put16le(&frame[8],c);if(SerialBT.hasClient())SerialBT.write(frame,sizeof(frame));}
