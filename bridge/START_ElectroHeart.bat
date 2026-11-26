@echo off
title ElectroHeart Bluetooth SPP Bridge
cd /d "%~dp0"
echo ==========================================
echo       ELECTROHEART - LOCAL SPP BRIDGE
echo ==========================================
where python >nul 2>nul
if errorlevel 1 (
  echo Python was not found. Install Python 3.10+ and tick "Add Python to PATH".
  pause
  exit /b 1
)
echo Installing required Python packages...
python -m pip install -r requirements.txt
if errorlevel 1 (
  echo Package installation failed. Check your internet connection and Python installation.
  pause
  exit /b 1
)
echo.
echo Starting bridge. Choose the ESP32 OUTGOING Bluetooth COM port.
python heart_bridge.py
pause
