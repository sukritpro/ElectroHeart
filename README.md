# ElectroHeart — Bluetooth Classic SPP + Python Bridge

Three-channel ESP32 heart-sound acquisition prototype. Bluetooth Classic SPP only; no BLE or Wi-Fi.

## Windows setup (recommended)
1. Install Python 3.10 or newer from python.org. During installation, enable **Add Python to PATH**.
2. Pair the ESP32 in Windows Bluetooth settings. The paired display name may be `ESP32-ElectroHeart` or `ESP32-HEART`; the bridge uses the Windows outgoing Bluetooth COM port.
3. Download/clone this repository, open the `bridge` folder and double-click `START_ElectroHeart.bat`.
4. The bridge lists serial ports. Select the ESP32 **Outgoing** Bluetooth COM port (not Incoming). If unsure, check Windows Bluetooth Settings → More Bluetooth settings → COM Ports.
5. Leave the bridge window open. It opens the local dashboard at `http://127.0.0.1:8000`.
6. Click **Connect to Bridge** on the dashboard.

Close Arduino Serial Monitor/Plotter and any other program using that COM port before starting the bridge. If the wrong port was selected, close the bridge window and start it again.

## Hardware
Original ESP32 / ESP32-WROOM only. Analog sensor outputs: GPIO34 (CH1), GPIO35 (CH2), GPIO32 (CH3), common GND. Never exceed 3.3 V at an ESP32 input. KY-037/KY-038 may need analog conditioning and gain/noise tuning. ESP32-S3/C3/S2 do not support this Classic SPP firmware.

## Binary protocol
Current dashboard/bridge protocol: 10-byte frames: `A5 5A | sequence uint16 LE | channel1 uint16 LE | channel2 uint16 LE | channel3 uint16 LE`. ADC range 0–4095. Bridge batches 40 decoded frames for the browser to reduce WebSocket overhead while preserving samples.

## Dashboard
Three independent waveforms and ADC readings, pause/resume display (acquisition continues), CSV export, selectable sample playback, and an experimental peak-interval BPM estimate. BPM/events are not clinically validated; S1/S2/S3/S4 classification is not implemented. Not for diagnosis.

## Mobile limitation
The Python bridge runs on the Windows computer connected to the ESP32. A phone/tablet can only view the dashboard if separately configured to reach that computer on the local network; this default bridge binds to localhost for safety. Generic browser support for Bluetooth Classic SPP is not universal.
