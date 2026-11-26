#!/usr/bin/env python3
"""ElectroHeart Windows Bluetooth Classic SPP bridge.
Auto-detects the active ESP32 COM port and supports the legacy 8-byte
and current 10-byte A5 5A binary frame formats.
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
frames = queue.Queue(maxsize=30000)
stop_event = threading.Event()


def detect_frame_format(port_name, timeout=2.0):
    """Return (8 or 10) only after observing two consecutive frame headers."""
    try:
        with serial.Serial(port_name, BAUD, timeout=0.15) as ser:
            data = bytearray()
            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                chunk = ser.read(512)
                if chunk:
                    data.extend(chunk)
                pos = data.find(b"\xA5\x5A")
                if pos >= 0:
                    del data[:pos]
                    if len(data) >= 12:
                        if data[8:10] == b"\xA5\x5A":
                            return 8
                        if data[10:12] == b"\xA5\x5A":
                            return 10
                    if len(data) > 64:
                        del data[:-12]
    except Exception as exc:
        print(f"  {port_name}: unavailable ({exc})")
    return None


def auto_detect_port():
    ports = list(list_ports.comports())
    ports.sort(key=lambda p: (0 if "bluetooth" in (p.description or "").lower() else 1, p.device))
    if not ports:
        raise RuntimeError("No COM ports found. Pair the ESP32 in Windows Bluetooth settings.")
    print("\nScanning COM ports for live ElectroHeart binary data...")
    for p in ports:
        print(f"  Testing {p.device} — {p.description}")
        frame_size = detect_frame_format(p.device)
        if frame_size:
            print(f"\n[FOUND] ESP32 data detected on {p.device} ({frame_size}-byte protocol).")
            return p.device, frame_size
    lines = "\n".join(f"  {p.device}: {p.description}" for p in ports)
    raise RuntimeError(
        "No live ElectroHeart frames detected on the available COM ports.\n"
        "Check that the ESP32 is powered and paired, close Arduino Serial Monitor/Plotter,\n"
        "and confirm Windows has an OUTGOING Bluetooth COM port.\nDetected ports:\n" + lines
    )


def put_event(item):
    try:
        frames.put_nowait(item)
    except queue.Full:
        try:
            frames.get_nowait()
            frames.put_nowait(item)
        except queue.Empty:
            pass


def serial_worker(port_name, frame_size):
    synthetic_seq = 0
    try:
        with serial.Serial(port_name, BAUD, timeout=0.1) as ser:
            print(f"[OK] Reading {port_name}. Leave this window open.")
            put_event(("status", f"ESP32 SPP active on {port_name}"))
            buf = bytearray()
            while not stop_event.is_set():
                chunk = ser.read(4096)
                if not chunk:
                    continue
                buf.extend(chunk)
                while len(buf) >= frame_size:
                    pos = buf.find(b"\xA5\x5A")
                    if pos < 0:
                        del buf[:-1]
                        break
                    if pos:
                        del buf[:pos]
                    if len(buf) < frame_size:
                        break
                    packet = buf[:frame_size]
                    del buf[:frame_size]
                    if frame_size == 10:
                        seq = packet[2] | (packet[3] << 8)
                        offset = 4
                    else:
                        seq = synthetic_seq & 0xFFFF
                        synthetic_seq += 1
                        offset = 2
                    values = [
                        packet[offset] | (packet[offset + 1] << 8),
                        packet[offset + 2] | (packet[offset + 3] << 8),
                        packet[offset + 4] | (packet[offset + 5] << 8),
                    ]
                    if all(0 <= v <= 4095 for v in values):
                        put_event(("frame", [seq, *values]))
    except Exception as exc:
        put_event(("error", f"Serial connection lost on {port_name}: {exc}. Restart the bridge and check the Bluetooth COM port."))


async def ws_handler(websocket):
    print("[OK] Dashboard connected to bridge.")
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
    port_name, frame_size = auto_detect_port()
    reader = threading.Thread(target=serial_worker, args=(port_name, frame_size), daemon=True)
    reader.start()
    handler = partial(SimpleHTTPRequestHandler, directory=str(ROOT))
    httpd = ThreadingHTTPServer((HTTP_HOST, HTTP_PORT), handler)
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    url = f"http://{HTTP_HOST}:{HTTP_PORT}/"
    print(f"\nElectroHeart dashboard: {url}")
    print(f"Bluetooth data bridge: ws://{WS_HOST}:{WS_PORT}")
    print("Dashboard will open automatically. Press Ctrl+C to stop the bridge.")
    try:
        async with websockets.serve(ws_handler, WS_HOST, WS_PORT, max_size=None, ping_interval=20):
            webbrowser.open(url)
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
