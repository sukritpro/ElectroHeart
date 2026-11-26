# ElectroHeart — 3-channel heart-sound monitor

ElectroHeart streams three analog sensor channels from an **original ESP32 / ESP32-WROOM** to a browser dashboard over **Bluetooth Classic SPP**. It does not use BLE or Wi-Fi.

## Repository

- `firmware/ElectroHeart_Classic_SPP.ino` — ESP32 acquisition firmware.
- `web/index.html` — responsive dashboard (Web Serial receiver).

## Hardware

| Sensor signal | ESP32 pin |
|---|---:|
| Channel 1 analog output | GPIO 34 |
| Channel 2 analog output | GPIO 35 |
| Channel 3 analog output | GPIO 32 |
| Sensor grounds | ESP32 GND |

Use the analog outputs of the microphone modules. Ensure every input remains between 0 V and 3.3 V. Do not connect a 5 V output to an ESP32 ADC pin. A stable analog front end, suitable biasing, gain and filtering are strongly recommended for heart-sound acquisition.

**Board compatibility:** use an original ESP32 / ESP32-WROOM board with Bluetooth Classic support. ESP32-S3 and ESP32-C3 do not support the Classic SPP implementation used here.

## Firmware upload

1. Install the Espressif ESP32 Arduino board package in Arduino IDE.
2. Select **ESP32 Dev Module** (or the matching original ESP32 board).
3. Open `firmware/ElectroHeart_Classic_SPP.ino`.
4. Select the USB upload port and upload.
5. Pair the Bluetooth device named **ESP32-HEART** from the computer's Bluetooth settings.

The USB serial monitor is diagnostics only. The data stream is sent over Bluetooth Classic SPP.

## Bluetooth packet format

The firmware sends one 8-byte frame per sample:

| Byte(s) | Meaning |
|---|---|
| 0–1 | Header: `A5 5A` |
| 2–3 | Channel 1, unsigned 16-bit little-endian ADC |
| 4–5 | Channel 2, unsigned 16-bit little-endian ADC |
| 6–7 | Channel 3, unsigned 16-bit little-endian ADC |

Nominal sample rate: 1,000 frames/second. ADC values are 12-bit (0–4095).

## Dashboard

Open `web/index.html` in a current desktop Chrome or Edge browser in a secure context (for local testing, use localhost or serve it through GitHub Pages/HTTPS).

On Windows:
1. Pair **ESP32-HEART** in Windows Bluetooth settings.
2. Open Device Manager → Ports (COM & LPT) and identify the outgoing Bluetooth serial COM port.
3. Open the dashboard using Chrome/Edge.
4. Click **Connect Bluetooth COM** and choose that COM port.
5. Use Pause/Resume, CSV export, and channel selection for audio output.

The browser reads the Windows virtual serial COM port using Web Serial. The Bluetooth COM port is created by the operating system after pairing.

## Important cross-platform limitation

A normal browser cannot universally connect to Bluetooth Classic SPP on every phone and computer. Web Bluetooth is a BLE API and is **not** a replacement for Classic SPP.

- **Windows desktop:** pair SPP and select its virtual COM port through Web Serial (supported Chromium browser).
- **Android:** a native Bluetooth Classic SPP companion app is required to receive SPP data and forward it to the web dashboard. A standard mobile browser does not expose generic SPP serial access.
- **macOS/Linux:** availability depends on OS serial-port setup and browser Web Serial support; a local SPP-to-serial route may be required.
- **iPhone/iPad:** generic Classic SPP is not available to ordinary web pages; a compatible approved accessory and companion app route is required.

The dashboard is responsive, but that does not remove operating-system Bluetooth API restrictions. No BLE fallback is implemented.

## Signal / medical-use caution

This project is an experimental acquisition and visualization prototype. Its displayed peak-interval BPM is provisional and can be wrong because of sensor placement, noise, analog conditioning and motion artifacts. It is not a medical device and must not be used for diagnosis or treatment. The current dashboard does not claim to identify S1/S2/S3/S4. Validate the analog front end and signal-processing algorithm against reference equipment before any clinical use.

## License

Add a license appropriate to your project before distributing or reusing the code.
