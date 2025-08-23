@echo off
echo Compiling and uploading ESP32-1 firmware...
echo.

REM Set the Arduino CLI path
set ARDUINO_CLI=C:\arduino-cli\arduino-cli.exe

REM Check if ESP32 is connected
echo Checking for connected boards...
%ARDUINO_CLI% board list

echo.
echo To compile (without uploading):
echo %ARDUINO_CLI% compile --fqbn esp32:esp32:esp32 ESP32-1.ino

echo.
echo To upload to ESP32 (replace COMX with your actual COM port):
echo %ARDUINO_CLI% upload -p COMX --fqbn esp32:esp32:esp32 ESP32-1.ino

echo.
echo Example for COM3:
echo %ARDUINO_CLI% upload -p COM3 --fqbn esp32:esp32:esp32 ESP32-1.ino

pause
