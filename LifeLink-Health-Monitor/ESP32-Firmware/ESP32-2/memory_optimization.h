#ifndef MEMORY_OPTIMIZATION_H
#define MEMORY_OPTIMIZATION_H

// Memory optimization defines for ESP32
#ifdef ESP32

// Reduce ArduinoJson memory usage
#define ARDUINOJSON_USE_LONG_LONG 0
#define ARDUINOJSON_USE_DOUBLE 0
#define ARDUINOJSON_DEFAULT_NESTING_LIMIT 6

// WiFi optimizations
#define CONFIG_LWIP_MAX_SOCKETS 4
#define CONFIG_LWIP_SO_REUSE 1

// Reduce HTTP client timeout
#define HTTPCLIENT_DEFAULT_TIMEOUT 5000

// String optimizations
#define USE_PROGMEM_STRINGS 1

// Buffer size optimizations
#define JSON_BUFFER_SIZE 384
#define GSM_RESPONSE_BUFFER_SIZE 128
#define GPS_BUFFER_SIZE 128

// Feature flags for conditional compilation
#define ENABLE_ADVANCED_LOGGING 0
#define ENABLE_DETAILED_DIAGNOSTICS 0
#define ENABLE_EXTENDED_GPS_INFO 0

// Memory-efficient F() macro usage
#ifdef USE_PROGMEM_STRINGS
  #define PSTR_WIFI_CONNECTING F("Connecting to WiFi...")
  #define PSTR_GPS_INITIALIZING F("Initializing GPS...")
  #define PSTR_GSM_INITIALIZING F("Initializing GSM...")
  #define PSTR_SD_INITIALIZING F("Initializing SD Card...")
  #define PSTR_BT_INITIALIZING F("Initializing Bluetooth...")
  #define PSTR_EMERGENCY_ACTIVE F("EMERGENCY ACTIVE")
  #define PSTR_DEVICE_READY F("Device Ready")
#else
  #define PSTR_WIFI_CONNECTING "Connecting to WiFi..."
  #define PSTR_GPS_INITIALIZING "Initializing GPS..."
  #define PSTR_GSM_INITIALIZING "Initializing GSM..."
  #define PSTR_SD_INITIALIZING "Initializing SD Card..."
  #define PSTR_BT_INITIALIZING "Initializing Bluetooth..."
  #define PSTR_EMERGENCY_ACTIVE "EMERGENCY ACTIVE"
  #define PSTR_DEVICE_READY "Device Ready"
#endif

// Function attributes for memory optimization
#define FLASH_FUNC __attribute__((section(".irom0.text")))
#define RAM_FUNC __attribute__((section(".iram1.text")))

// Memory debugging (disabled in production)
#ifdef DEBUG_MEMORY
  #define MEM_DEBUG(x) Serial.println(x)
  #define MEM_DEBUG_FREE() Serial.println("Free heap: " + String(ESP.getFreeHeap()))
#else
  #define MEM_DEBUG(x)
  #define MEM_DEBUG_FREE()
#endif

#endif // ESP32

#endif // MEMORY_OPTIMIZATION_H
