# ElectroHeart — Direct Bluetooth Classic SPP

ElectroHeart uses the same connection architecture as the SMART_SHOE dashboard: Windows Bluetooth pairing followed by the browser Web Serial API. **No Python bridge, BLE, Wi-Fi, Firebase, or local relay is required.**

## Windows connection
1. Use an original ESP32 / ESP32-WROOM board (Classic Bluetooth SPP is not supported by ESP32-S3/C3/S2).
2. Upload `firmware/ElectroHeart_ClassicSPP.ino`.
3. Pair `ESP32-HEART` in Windows Bluetooth settings.
4. Open the GitHub Pages site in desktop Chrome or Edge over HTTPS.
5. Close Arduino Serial Monitor/Plotter and any other app using the Bluetooth COM port.
6. Click **Connect Bluetooth COM**. In the browser port picker, select the ESP32 **Outgoing** Bluetooth serial COM port and grant permission.
7. Dashboard reads the 10-byte binary sample frames directly at 115200 baud.

## Protocol
Each frame is 10 bytes: `A5 5A | sequence uint16 LE | CH1 uint16 LE | CH2 uint16 LE | CH3 uint16 LE`. ADC readings are 0–4095. Analog sensor inputs are GPIO34, GPIO35, GPIO32. Never apply more than 3.3 V to an ESP32 pin.

## Browser limitations
Web Serial requires desktop Chrome/Edge and a secure origin (GitHub Pages HTTPS or localhost). Bluetooth Classic SPP is exposed by Windows as a virtual COM port. Choose the outgoing port. Generic mobile browser access to Classic SPP is not supported consistently.

## Dashboard notes
Three independent waveforms, ADC readings, experimental peak-interval BPM estimates, CSV export, display pause/resume, and sample playback. BPM is not clinically validated; S1/S2/S3/S4 classification is not implemented. Educational/research prototype only.
