# ESP32-2 Memory Optimization Guide

This document explains the optimizations made to resolve the IRAM overflow error.

## Problem
The original ESP32-2 firmware was consuming too much IRAM (Instruction RAM) memory, causing a compilation error:
```
IRAM0 segment data does not fit.
region `iram0_0_seg' overflowed by 484 bytes
```

## Solutions Implemented

### 1. Code Optimizations
- **Function Attributes**: Added `ICACHE_FLASH_ATTR` to move large functions from IRAM to Flash memory
- **String Optimizations**: Used `F()` macro for constant strings to store them in Flash instead of RAM
- **Buffer Size Reduction**: Reduced JSON buffer sizes from 1024 bytes to 256-512 bytes
- **Conditional Compilation**: Made optional features conditional based on configuration flags

### 2. ArduinoJson Optimizations
```cpp
#define ARDUINOJSON_USE_LONG_LONG 0
#define ARDUINOJSON_USE_DOUBLE 0  
#define ARDUINOJSON_DEFAULT_NESTING_LIMIT 6
```

### 3. Compiler Flags (platformio.ini)
```ini
build_flags = 
    -Os                           ; Optimize for size
    -DCORE_DEBUG_LEVEL=1          ; Reduce debug messages
    -ffunction-sections           ; Place functions in separate sections
    -fdata-sections              ; Place data in separate sections
    -Wl,--gc-sections            ; Enable garbage collection of unused sections
```

### 4. Library Optimizations
- Reduced HTTP timeouts
- Optimized WiFi buffer sizes
- Streamlined GSM response handling
- Simplified JSON payloads for data transmission

### 5. Runtime Optimizations
- Increased loop delays to reduce memory fragmentation
- Less frequent heap monitoring
- Conditional feature execution based on configuration
- Optimized LED blinking patterns

## Key Changes Made

### Functions Moved to Flash Memory
- `loadConfiguration()`
- `saveConfiguration()`
- `sendDataToServer()`
- `sendDataViaGSM()`
- `sendGSMCommand()`
- `sendBluetoothStatus()`
- `sendEmergencyAlert()`

### Reduced Buffer Sizes
- JSON documents: 1024 → 256-512 bytes
- GSM response buffer: Unlimited → 128 bytes with truncation
- String reservations added to prevent fragmentation

### Timing Optimizations
- GPS read interval: 10s → 15s
- Server update interval: 30s → 60s
- GSM check interval: 60s → 120s
- Battery check interval: 30s → 60s
- Main loop delay: 100ms → 500ms

## Build Instructions

### Option 1: Using PlatformIO (Recommended)
```bash
pio run
pio run --target upload
```

### Option 2: Using Arduino IDE
1. Open `ESP32-2.ino` in Arduino IDE
2. Go to Tools → Board → ESP32 Dev Module
3. Set these options:
   - Partition Scheme: "Huge APP (3MB No OTA/1MB SPIFFS)"
   - PSRAM: "Enabled"
   - Arduino Runs On: "Core 1"
   - Events Run On: "Core 1"
4. Compile and upload

### Option 3: Using Build Script
Run `build_optimized.bat` for automated compilation with optimizations.

## Memory Usage Verification

After implementing these optimizations:
- IRAM usage should be reduced by approximately 500+ bytes
- Flash memory usage may increase slightly (acceptable trade-off)
- RAM usage optimized through better buffer management

## Additional Notes

1. **SD Library Conflict**: Ensure only the ESP32 SD library is used, not the generic Arduino SD library.

2. **Feature Flags**: You can disable features to save more memory:
   ```cpp
   config.gpsEnabled = false;     // Disable GPS
   config.gsmEnabled = false;     // Disable GSM
   config.bluetoothEnabled = false; // Disable Bluetooth
   config.sdCardEnabled = false;  // Disable SD logging
   ```

3. **Performance Impact**: These optimizations may slightly reduce performance but significantly improve memory usage and compilation success.

4. **Monitoring**: Use the Bluetooth status command to monitor heap usage in real-time.

## Troubleshooting

If you still get IRAM overflow errors:
1. Disable more optional features
2. Further reduce JSON buffer sizes
3. Move more functions to Flash memory using `ICACHE_FLASH_ATTR`
4. Consider splitting the firmware into multiple smaller programs

## Memory Usage Tips

- Monitor heap usage: `ESP.getFreeHeap()`
- Use String.reserve() to prevent fragmentation
- Prefer const char* over String for static text
- Use F() macro consistently for constant strings
- Avoid dynamic memory allocation in tight loops
