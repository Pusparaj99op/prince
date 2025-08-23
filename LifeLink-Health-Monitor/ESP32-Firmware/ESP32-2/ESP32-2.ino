/*
 * LifeLink Health Monitor - ESP32-2 (Location & Communication)
 * 
 * This firmware handles:
 * - GPS location tracking (NEO-6M-0-001)
 * - GSM communication (SIM800L)
 * - Data logging to SD card (optional)
 * - Backup communication when WiFi is unavailable
 * - Emergency SMS alerts
 * - Coordinates with ESP32-1 for complete health monitoring
 * 
 * Educational purpose only - YCCE Hackathon
 */

#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SoftwareSerial.h>
#include <TinyGPS++.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include <BluetoothSerial.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <esp_sleep.h>

// Include memory optimization settings
#include "memory_optimization.h"

// Compiler optimizations for IRAM usage
#if defined(ESP32)
  #define ICACHE_FLASH_ATTR IRAM_ATTR
#endif

// Reduce ArduinoJson memory usage
#define ARDUINOJSON_USE_LONG_LONG 0
#define ARDUINOJSON_USE_DOUBLE 0
#define ARDUINOJSON_DEFAULT_NESTING_LIMIT 6

// Version Information
#define FIRMWARE_VERSION "1.0.0"
#define DEVICE_TYPE "ESP32-2"
#define DEVICE_NAME "LifeLink-Communication"

// Pin Definitions
#define GPS_TX_PIN 16
#define GPS_RX_PIN 17
#define GSM_TX_PIN 26
#define GSM_RX_PIN 27
#define SD_CS_PIN 5
#define SD_MOSI_PIN 23
#define SD_MISO_PIN 19
#define SD_SCK_PIN 18
#define BATTERY_PIN 34
#define GPS_POWER_PIN 25
#define GSM_POWER_PIN 33
#define STATUS_LED_PIN 2
#define EMERGENCY_BUTTON_PIN 0

// Communication Settings
#define GPS_BAUD 9600
#define GSM_BAUD 9600
#define SERIAL_BAUD 115200

// Timing Constants (reduced for memory optimization)
#define GPS_READ_INTERVAL 15000      // 15 seconds (was 10)
#define SERVER_UPDATE_INTERVAL 60000 // 60 seconds (was 30)
#define GSM_CHECK_INTERVAL 120000    // 2 minutes (was 1)
#define BATTERY_CHECK_INTERVAL 60000 // 60 seconds (was 30)
#define EMERGENCY_BUTTON_PRESS_TIME 3000 // 3 seconds
#define MAX_GPS_WAIT_TIME 30000      // 30 seconds (was 60)
#define GSM_INIT_TIMEOUT 20000       // 20 seconds (was 30)
#define WIFI_RETRY_INTERVAL 300000   // 5 minutes

// GPS and GSM Objects
SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);
SoftwareSerial gsmSerial(GSM_RX_PIN, GSM_TX_PIN);
TinyGPSPlus gps;
BluetoothSerial SerialBT;
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 19800, 3600000); // UTC+5:30 for India
HTTPClient http;
Preferences preferences;

// Device Configuration
struct DeviceConfig {
  String deviceId;
  String deviceName;
  String macAddress;
  String homeWifiSSID;
  String homeWifiPassword;
  String serverURL;
  String apiKey;
  bool isConfigured;
  
  // User Information
  String fullName;
  String emergencyContactName;
  String emergencyContactPhone;
  String hospitalName;
  String hospitalPhone;
  
  // GSM Configuration
  String gsmAPN;
  String gsmUser;
  String gsmPassword;
  
  // Feature Flags
  bool gpsEnabled;
  bool gsmEnabled;
  bool sdCardEnabled;
  bool bluetoothEnabled;
  bool emergencySMSEnabled;
} config;

// Location Data Structure
struct LocationData {
  double latitude;
  double longitude;
  double altitude;
  float speed;
  float heading;
  int satellites;
  float hdop;
  bool valid;
  unsigned long timestamp;
  String address; // Reverse geocoded address (optional)
} locationData;

// System Status Structure
struct SystemStatus {
  bool wifiConnected;
  bool gsmConnected;
  bool gpsConnected;
  bool sdCardMounted;
  bool serverReachable;
  float batteryVoltage;
  int batteryLevel;
  int wifiRSSI;
  int gsmSignalStrength;
  unsigned long uptime;
  unsigned long freeHeap;
  bool emergencyMode;
} systemStatus;

// State Variables
bool emergencyButtonPressed = false;
unsigned long emergencyButtonPressStart = 0;
unsigned long lastGPSRead = 0;
unsigned long lastServerUpdate = 0;
unsigned long lastGSMCheck = 0;
unsigned long lastBatteryCheck = 0;
unsigned long lastWiFiRetry = 0;
bool setupMode = false;
File dataLogFile;
String currentDate = "";

// Function prototypes for functions defined in ESP32-2_functions.ino
void loadConfiguration();
void saveConfiguration();
void initializeGPS();
void initializeGSM();
void initializeSDCard();
void initializeBluetooth();
void initializeWiFi();
void connectToWiFi();
void readGPSData();
void checkBatteryLevel();
void handleEmergencyButton(unsigned long currentTime);
void triggerEmergencyMode();
void handleEmergencyMode();
void sendDataToServer();
void sendDataViaGSM();
bool sendGSMCommand(String command, String expectedResponse, unsigned long timeout);
void checkGSMNetworkRegistration();
void getGSMSignalStrength();
String getGSMResponse(String command, unsigned long timeout);
void checkGSMConnection();
bool sendEmergencySMS(String message);
bool waitForGSMResponse(String expectedResponse, unsigned long timeout);
void handleWiFiConnection(unsigned long currentTime);
void sendEmergencyAlert(String message);
void testServerConnection();
void createDailyLogFile();
void logDataToSDCard();
void logEmergencyToSDCard(String message);
void handleBluetoothCommands();
void sendBluetoothStatus();
void sendBluetoothLocation();
void enterLightSleep(unsigned long duration);
void printSystemStatus();
bool initializeGPRSConnection();
void sendHTTPPostViaGSM(String jsonData);

void setup() {
  Serial.begin(SERIAL_BAUD);
  Serial.println(F("=== LifeLink ESP32-2 Starting ==="));
  Serial.println(F("Firmware Version: " FIRMWARE_VERSION));
  
  // Initialize preferences
  preferences.begin("lifelink2", false);
  
  // Initialize pins
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(GPS_POWER_PIN, OUTPUT);
  pinMode(GSM_POWER_PIN, OUTPUT);
  pinMode(EMERGENCY_BUTTON_PIN, INPUT_PULLUP);
  pinMode(BATTERY_PIN, INPUT);
  
  // Power on GPS and GSM modules
  digitalWrite(GPS_POWER_PIN, HIGH);
  digitalWrite(GSM_POWER_PIN, HIGH);
  delay(2000);
  
  // Load configuration
  loadConfiguration();
  
  // Initialize components (conditional based on config)
  if (config.gpsEnabled) initializeGPS();
  if (config.gsmEnabled) initializeGSM();
  if (config.sdCardEnabled) initializeSDCard();
  if (config.bluetoothEnabled) initializeBluetooth();
  initializeWiFi();
  
  // Initialize system status
  systemStatus.emergencyMode = false;
  systemStatus.uptime = millis();
  
  Serial.println(F("=== ESP32-2 Ready ==="));
  
  // Flash status LED to indicate ready
  for (int i = 0; i < 3; i++) {
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(200);
    digitalWrite(STATUS_LED_PIN, LOW);
    delay(200);
  }
}

void loop() {
  unsigned long currentTime = millis();
  
  // Update system uptime
  systemStatus.uptime = currentTime;
  
  // Handle emergency button (highest priority)
  handleEmergencyButton(currentTime);
  
  // Check battery level periodically
  if (currentTime - lastBatteryCheck >= BATTERY_CHECK_INTERVAL) {
    checkBatteryLevel();
    lastBatteryCheck = currentTime;
  }
  
  // Read GPS data
  if (currentTime - lastGPSRead >= GPS_READ_INTERVAL) {
    readGPSData();
    lastGPSRead = currentTime;
  }
  
  // WiFi connection management
  handleWiFiConnection(currentTime);
  
  // Send data to server (reduced frequency to save memory)
  if (currentTime - lastServerUpdate >= SERVER_UPDATE_INTERVAL) {
    if (systemStatus.wifiConnected) {
      sendDataToServer();
    } else if (systemStatus.gsmConnected && config.gsmEnabled) {
      sendDataViaGSM();
    }
    lastServerUpdate = currentTime;
  }
  
  // GSM management (only if enabled)
  if (config.gsmEnabled && currentTime - lastGSMCheck >= GSM_CHECK_INTERVAL) {
    if (!systemStatus.wifiConnected) {
      checkGSMConnection();
    }
    lastGSMCheck = currentTime;
  }
  
  // Log data to SD card (only if mounted)
  if (systemStatus.sdCardMounted && config.sdCardEnabled) {
    logDataToSDCard();
  }
  
  // Status LED heartbeat (simple)
  digitalWrite(STATUS_LED_PIN, (currentTime / 2000) % 2);
  
  // Handle Bluetooth commands (only if enabled)
  if (config.bluetoothEnabled) {
    handleBluetoothCommands();
  }
  
  // Emergency mode handling
  if (systemStatus.emergencyMode) {
    handleEmergencyMode();
  }
  
  // Update free heap less frequently to save processing
  if (currentTime % 10000 < 100) {
    systemStatus.freeHeap = ESP.getFreeHeap();
  }
  
  // Increased delay to reduce CPU load and memory fragmentation
  delay(500);
}