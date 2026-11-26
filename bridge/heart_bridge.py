#!/usr/bin/env python3
"""ElectroHeart Windows Bluetooth Classic SPP bridge.
Reads 10-byte A5 5A + sequence + three ADC uint16 little-endian frames.
"""
import asyncio
import json
import queue
import threading
import time
import webbrowser
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import serial
from serial.tools import list_ports
import websockets

ROOT = Path(__file__).resolve().parent.parent
HTTP_HOST, HTTP_PORT = "127.0.0.1", 8000
WS_HOST, WS_PORT = "127.0.0.1", 8765
BAUD = 115200
FRAME_SIZE = 10
frames = queue.Queue(maxsize=30000)
stop_event = threading.Event()


def choose_port():
    ports = sorted(list(list_ports.comports()), key=lambda p: p.device)
    if not ports:
        raise RuntimeError("No serial COM ports found. Pair the ESP32 in Windows Bluetooth settings first.")
    print("\nDetected serial ports:")
    for i, p in enumerate(ports, 1):
        print(f"  {i}. {p.device:8} {p.description}")
    print("\nSelect the ESP32 Bluetooth SPP OUTGOING port (not Incoming).")
    while True:
        choice = input("Enter list number (or type COM number, e.g. COM7): ").strip().upper()
        if choice.startswith("COM"):
            if any(p.device.upper() == choice for p in ports):
                return choice
            print("That COM port is not in the detected list.")
        else:
            try:
                n = int(choice)
                if 1 <= n <= len(ports):
                    return ports[n - 1].device
            except ValueError:
                pass
            print("Enter a valid list number or COM name.")


def put_event(item):
    try:
        frames.put_nowait(item)
    except queue.Full:
        try:
            frames.get_nowait()
            frames.put_nowait(item)
        except queue.Empty:
            pass


def serial_worker(port_name):
    try:
        with serial.Serial(port_name, BAUD, timeout=0.1) as ser:
            print(f"\n[OK] Opened {port_name}. Waiting for ESP32 binary frames...")
            put_event(("status", f"Serial open on {port_name}; waiting for sensor data"))
            buf = bytearray()
            while not stop_event.is_set():
                chunk = ser.read(4096)
                if not chunk:
                    continue
                buf.extend(chunk)
                while len(buf) >= FRAME_SIZE:
                    pos = buf.find(b"\xA5\x5A")
                    if pos < 0:
                        del buf[:-1]
                        break
                    if pos:
                        del buf[:pos]
                    if len(buf) < FRAME_SIZE:
                        break
                    packet = buf[:FRAME_SIZE]
                    del buf[:FRAME_SIZE]
                    seq = packet[2] | (packet[3] << 8)
                    values = [
                        packet[4] | (packet[5] << 8),
                        packet[6] | (packet[7] << 8),
                        packet[8] | (packet[9] << 8),
                    ]
                    if all(0 <= v <= 4095 for v in values):
                        put_event(("frame", [seq, *values]))
    except Exception as exc:
        put_event(("error", f"Could not read {port_name}: {exc}. Check that it is the ESP32 OUTGOING port and no other app is using it."))
        print(f"\n[ERROR] {exc}")
        print("Close this window, close Arduino Serial Monitor/Plotter, then restart and choose the correct OUTGOING COM port.")


async def ws_handler(websocket):
    print("[OK] Dashboard connected to local bridge.")
    put_event(("status", "Dashboard connected; reading ESP32 Bluetooth data"))
    try:
        while True:
            kind, payload = await asyncio.to_thread(frames.get)
            if kind == "frame":
                batch = [payload]
                while len(batch) < 40:
                    try:
                        k, p = frames.get_nowait()
                    except queue.Empty:
                        break
                    if k == "frame":
                        batch.append(p)
                    else:
                        await websocket.send(json.dumps({"type": k, "message": p}))
                await websocket.send(json.dumps({"type": "batch", "frames": batch}, separators=(",", ":")))
            else:
                await websocket.send(json.dumps({"type": kind, "message": payload}))
    except websockets.ConnectionClosed:
        print("[INFO] Dashboard disconnected.")


async def main():
    port_name = choose_port()
    # Opening here gives an immediate, clear error if this is not the usable SPP port.
    try:
        ser = serial.Serial(port_name, BAUD, timeout=0.1)
        ser.close()
    except Exception as exc:
        raise RuntimeError(f"Cannot open {port_name}: {exc}. Choose the ESP32 OUTGOING Bluetooth COM port.") from exc

    reader = threading.Thread(target=serial_worker, args=(port_name,), daemon=True)
    reader.start()
    handler = partial(SimpleHTTPRequestHandler, directory=str(ROOT))
    httpd = ThreadingHTTPServer((HTTP_HOST, HTTP_PORT), handler)
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    url = f"http://{HTTP_HOST}:{HTTP_PORT}/"
    print(f"\nElectroHeart local dashboard: {url}")
    print(f"WebSocket bridge: ws://{WS_HOST}:{WS_PORT}")
    print("Keep this window open while using the dashboard. Press Ctrl+C to stop.")
    webbrowser.open(url)
    try:
        async with websockets.serve(ws_handler, WS_HOST, WS_PORT, max_size=None, ping_interval=20):
            await asyncio.Future()
    finally:
        stop_event.set()
        httpd.shutdown()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nElectroHeart bridge stopped.")
    except Exception as exc:
        print(f"\n[ERROR] {exc}")
        input("Press Enter to close...")
