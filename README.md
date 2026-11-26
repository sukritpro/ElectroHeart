# ElectroHeart — Bluetooth Classic SPP

Three-channel ESP32 heart-sound acquisition prototype. This version uses **Bluetooth Classic SPP only** (not BLE and not Wi-Fi).

## Current files
- `index.html`, `styles.css`, `app.js`: responsive browser dashboard
- `firmware/ElectroHeart_ClassicSPP.ino`: matching ESP32 firmware

## Hardware
Use an **original ESP32 / ESP32-WROOM** board with Bluetooth Classic support.

| Sensor | ESP32 analog pin |
|---|---:|
| Channel 1 | GPIO34 |
| Channel 2 | GPIO35 |
| Channel 3 | GPIO32 |

Connect each sensor's analog output (AO) to its corresponding ADC pin and share GND. Ensure analog voltage never exceeds 3.3 V. KY-037/KY-038 modules may need analog conditioning and careful gain/noise tuning.

**ESP32-S3 and ESP32-C3 do not support this Bluetooth Classic SPP firmware.** Select an original ESP32 board, such as ESP32 Dev Module.

## Firmware upload
1. Install the Espressif ESP32 board package in Arduino IDE.
2. Select **ESP32 Dev Module** for an original ESP32-WROOM board.
3. Select the correct USB COM port.
4. Open `firmware/ElectroHeart_ClassicSPP.ino` and upload.
5. Pair `ESP32-HEART` from the computer's Bluetooth settings.

The firmware sends 4,000 frames/s (40 kB/s raw payload). This high rate must be tested on the actual board and radio link; reduce the rate if data is dropped. USB serial is diagnostics only; the binary stream is sent over SPP.

## Browser connection — Windows
1. Use current Chrome or Edge.
2. Pair the ESP32 from Windows Bluetooth settings.
3. Identify its **outgoing** Bluetooth serial COM port in Device Manager → Ports (COM & LPT).
4. Open the dashboard over HTTPS (GitHub Pages) or localhost.
5. Press **Connect Bluetooth COM** and select that outgoing COM port.

The dashboard uses the Web Serial API and opens the COM port at 115200 baud. Windows Bluetooth virtual COM ports commonly ignore this baud setting for SPP.

## Mobile and other operating systems — important limitation
A normal web page cannot universally open Bluetooth Classic SPP on every phone, tablet, and computer.
- Android: a native Android SPP companion app is generally needed to receive the stream and forward it to the web dashboard; that companion is not included.
- iPhone/iPad: generic Bluetooth Classic SPP access is not available to ordinary web pages.
- macOS/Linux: support depends on OS Bluetooth serial-port setup and browser serial API support.

The dashboard layout is responsive, but the connection layer is not universally available on every mobile browser. Web Bluetooth is a BLE API and is not used here.

## Binary protocol
Each frame is exactly 10 bytes:
`A5 5A | sequence uint16 LE | channel1 uint16 LE | channel2 uint16 LE | channel3 uint16 LE`

ADC values are 0–4095. Sequence wraps at 65535. SPP is a byte stream; the browser parser searches for the header and handles partial frames.

## Dashboard features
- Three independent live waveform plots
- Latest ADC value for each channel
- Pause/resume graph display (acquisition continues)
- CSV export of received ADC values
- Optional playback of received samples
- Peak-interval BPM estimate with no fabricated default value

## Signal-processing and medical disclaimer
The current BPM logic detects amplitude peak candidates. It is **not** a validated S1 detector, does not classify S1/S2/S3/S4, and is not suitable for clinical decisions. Accurate heart-sound segmentation requires signal conditioning, sensor calibration, artifact rejection, and validation against reference recordings. Displayed BPM is experimental and may be inaccurate. This is not a medical device.
