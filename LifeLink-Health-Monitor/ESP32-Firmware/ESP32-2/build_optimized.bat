@echo off
echo Building ESP32-2 firmware with memory optimizations...

REM Set Arduino CLI path (adjust as needed)
set ARDUINO_CLI=arduino-cli

REM Board configuration
set BOARD=esp32:esp32:esp32dev

REM Build flags for memory optimization
set BUILD_FLAGS=-DCORE_DEBUG_LEVEL=1 -DARDUINOJSON_USE_LONG_LONG=0 -DARDUINOJSON_USE_DOUBLE=0 -Os -ffunction-sections -fdata-sections

echo Compiling with optimizations for reduced IRAM usage...

%ARDUINO_CLI% compile --fqbn %BOARD% --build-property "compiler.c.extra_flags=%BUILD_FLAGS%" --build-property "compiler.cpp.extra_flags=%BUILD_FLAGS%" --build-property "compiler.c.elf.extra_flags=-Wl,--gc-sections" ESP32-2.ino

if %ERRORLEVEL% EQU 0 (
    echo Build successful!
    echo Upload with: %ARDUINO_CLI% upload --fqbn %BOARD% --port COM_PORT ESP32-2.ino
) else (
    echo Build failed with error code %ERRORLEVEL%
)

pause
