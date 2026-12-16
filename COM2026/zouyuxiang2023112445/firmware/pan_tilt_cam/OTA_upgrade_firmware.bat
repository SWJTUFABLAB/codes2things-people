@echo off
setlocal
REM ============================================================
REM  ESP32 OTA wireless flash: compile + upload over WiFi
REM  Board must be powered (switch ON) and connected to hotspot.
REM  Usage:  OTA_upgrade_firmware.bat [IP]   (default 192.168.94.2, 2026-12-09)
REM  Hotspot DHCP may change: check serial output / ARP and pass the real IP if needed.
REM  USB is only for brick rescue / first flash.
REM ============================================================

set "IP=%~1"
if "%IP%"=="" set "IP=192.168.94.2"

set "CLI=D:\Program Files\forEmbeddedDeve\arduino ide\resources\app\lib\backend\resources\arduino-cli.exe"
set "FQBN=esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB,CDCOnBoot=default,PSRAM=opi"
set "ARDUINO_DIRECTORIES_DATA=D:\DevTools\Arduino15"
set "PY=D:\noSpaceLocation\miniconda\envs\deskpet\python.exe"
set "ESPOTA=D:\DevTools\Arduino15\packages\esp32\hardware\esp32\3.3.12\tools\espota.py"
set "SKETCH=%~dp0"
if "%SKETCH:~-1%"=="\" set "SKETCH=%SKETCH:~0,-1%"
set "BUILD=%TEMP%\deskpet_ota_build"

echo [1/2] compile -^> %BUILD%
"%CLI%" compile --fqbn "%FQBN%" --output-dir "%BUILD%" "%SKETCH%" || goto :err
if not exist "%BUILD%\pan_tilt_cam.ino.bin" (
    echo bin not found in %BUILD%
    goto :err
)

echo [2/2] OTA upload to %IP% (do not power off the board)
%PY% "%ESPOTA%" -i %IP% -p 3232 --auth= -f "%BUILD%\pan_tilt_cam.ino.bin" || goto :err

echo.
echo OTA DONE. Board is rebooting with new firmware.
goto :eof

:err
echo.
echo OTA FAILED. Check: board online? hotspot connected? IP correct?
exit /b 1
