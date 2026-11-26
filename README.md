# ElectroHeart — Bluetooth Classic SPP
Three-channel ESP32 heart-sound acquisition prototype. Bluetooth Classic SPP only; no BLE or Wi-Fi.

## Hardware
Use an original ESP32 / ESP32-WROOM board with Classic Bluetooth. Connect sensor analog outputs to GPIO34 (CH1), GPIO35 (CH2), GPIO32 (CH3), and common GND. Never exceed 3.3 V at an ESP32 input. KY-037/KY-038 may need analog conditioning and gain/noise tuning.

**ESP32-S3/C3/S2 do not support this Bluetooth Classic SPP firmware.** Select ESP32 Dev Module for original ESP32-WROOM.

## Upload firmware
Install Espressif ESP32 board support in Arduino IDE, select ESP32 Dev Module and the correct USB COM port, open firmware/ElectroHeart_ClassicSPP.ino and upload. Pair ESP32-HEART in Windows Bluetooth settings.

## Windows browser connection
Use current Chrome or Edge on Windows over HTTPS. Pair ESP32-HEART, locate its outgoing Bluetooth serial COM port in Windows Bluetooth settings, open this dashboard and press Connect Bluetooth COM, then choose that outgoing COM port. This site uses Web Serial to read the virtual COM port at 115200 baud.

## Mobile / OS limitation
The dashboard layout is responsive, but ordinary web pages cannot universally access Bluetooth Classic SPP on all devices. Android generally needs a native SPP companion/serial-forwarding app (not included here). iPhone/iPad browsers cannot access generic Classic SPP. macOS/Linux support depends on OS serial-port setup and browser Web Serial support.

## Binary protocol
10-byte frames: A5 5A | sequence uint16 LE | channel1 uint16 LE | channel2 uint16 LE | channel3 uint16 LE. ADC range 0–4095. The receiver resynchronizes on the two-byte header and handles partial serial reads.

## Dashboard
Three separate waveforms and ADC readings, pause/resume display (acquisition continues), CSV export, selectable sample playback, and an experimental peak-interval BPM estimate with no placeholder value.

## Safety / analysis limitations
Peak events are amplitude candidates only. This initial build does not validate S1/S2/S3/S4 classification, and BPM is not clinically validated. Do not use for diagnosis or clinical decisions. The firmware's 4 kframes/s SPP throughput must be bench-tested; reduce sample rate if frames are dropped.