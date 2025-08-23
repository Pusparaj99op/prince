/*
 * LifeLink Health Monitor - ESP32-1 (Primary Health Monitor)
 * 
 * This firmware handles:
 * - Body temperature monitoring (DS18B20)
 * - Heart rate and SpO2 monitoring (MAX30110)
 * - Pulse sensing (XD-58C)
 * - Fall detection (ACCELEROMETER GY-61)
 * - Environmental monitoring (BMP180)
 * - ECG monitoring (AD8232) - optional
 * - OLED display
 * - Buzzer and vibrator alerts
 * - Device setup via captive portal
 * 
 * Educational purpose only - YCCE Hackathon
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <MAX30105.h>
#include <heartRate.h>
#include <spo2_algorithm.h>
#include <Adafruit_BMP085.h>
#include <Preferences.h>
#include <esp_wifi.h>
#include <WiFiUdp.h>
#include <NTPClient.h>

// Version Information
#define FIRMWARE_VERSION "1.0.0"
#define DEVICE_TYPE "ESP32-1"
#define DEVICE_NAME "LifeLink-Primary"

// Pin Definitions
#define ONE_WIRE_BUS 4        // DS18B20 temperature sensor
#define PULSE_INPUT 34        // Pulse sensor input (XD-58C)
#define PULSE_FADE 5          // Pulse sensor fade LED
#define PULSE_BLINK 19        // Pulse sensor blink LED
#define ACCELEROMETER_X 35    // GY-61 X axis
#define ACCELEROMETER_Y 32    // GY-61 Y axis  
#define ACCELEROMETER_Z 33    // GY-61 Z axis
#define ECG_INPUT 36          // AD8232 ECG input (optional)
#define ECG_LO_PLUS 37        // AD8232 LO+ (optional)
#define ECG_LO_MINUS 38       // AD8232 LO- (optional)
#define BUZZER_PIN 25         // Buzzer output
#define VIBRATOR_PIN 26       // Vibrator motor
#define BUTTON_PIN 27         // Tactile button
#define STATUS_LED 2          // Built-in LED

// I2C pins for OLED and sensors
#define SDA_PIN 21
#define SCL_PIN 22

// Network Configuration
#define AP_SSID "Life Link"
#define AP_PASSWORD "Life Link"
#define DNS_PORT 53
#define WEB_PORT 80

// Timing Constants
#define SENSOR_READ_INTERVAL 30000    // 30 seconds
#define DISPLAY_TIMEOUT 30000         // 30 seconds
#define HEARTBEAT_INTERVAL 5000       // 5 seconds
#define FALL_THRESHOLD 2.5            // G-force threshold for fall detection
#define TEMPERATURE_PRECISION 12      // DS18B20 precision
#define MAX_WIFI_RETRY 10
#define NTP_UPDATE_INTERVAL 3600000   // 1 hour

// Sensor Objects
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);
MAX30105 particleSensor;
Adafruit_BMP085 bmp;
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 19800, NTP_UPDATE_INTERVAL); // UTC+5:30 for India

// Web Server Objects
WebServer server(WEB_PORT);
DNSServer dnsServer;
HTTPClient http;

// Storage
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
  
  // Sensor Thresholds
  float minHeartRate;
  float maxHeartRate;
  float minSpO2;
  float minTemperature;
  float maxTemperature;
  int batteryLowThreshold;
  
  // Feature Flags
  bool fallDetectionEnabled;
  bool heartRateMonitoringEnabled;
  bool temperatureMonitoringEnabled;
  bool ecgMonitoringEnabled;
  bool buzzerEnabled;
  bool vibratorEnabled;
} config;

// Sensor Data Structure
struct SensorData {
  float heartRate;
  float spO2;
  float bodyTemperature;
  float envTemperature;
  float pressure;
  float altitude;
  float accelerometerX;
  float accelerometerY;
  float accelerometerZ;
  float accelerometerMagnitude;
  bool fallDetected;
  float ecgValue;
  int pulseValue;
  float batteryVoltage;
  int batteryLevel;
  int signalStrength;
  unsigned long timestamp;
  bool dataValid;
} sensorData;

// System State Variables
bool setupMode = false;
bool displayOn = false;
unsigned long lastSensorRead = 0;
unsigned long lastDisplayUpdate = 0;
unsigned long lastServerUpdate = 0;
unsigned long displayOffTime = 0;
unsigned long lastHeartbeat = 0;
unsigned long buttonPressTime = 0;
bool buttonPressed = false;
int wifiRetryCount = 0;
bool serverConnected = false;

// Heart rate calculation variables
const byte RATE_ARRAY_SIZE = 4;
long rateValues[RATE_ARRAY_SIZE];
long rateValuesSpO2[RATE_ARRAY_SIZE];
byte rateIndex = 0;
byte rateIndexSpO2 = 0;
long lastBeat = 0;
int beatsPerMinute;
bool fingerDetected = false;

// SpO2 variables
uint32_t irBuffer[100];
uint32_t redBuffer[100];
int32_t bufferLength = 100;
int32_t spo2;
int8_t validSPO2;
int32_t heartRateFromSpO2;
int8_t validHeartRate;

void setup() {
  Serial.begin(115200);
  Serial.println(F("=== LifeLink Health Monitor ESP32-1 Starting ==="));
  Serial.println(F("Firmware Version: " FIRMWARE_VERSION));
  
  // Initialize preferences
  preferences.begin("lifelink", false);
  
  // Initialize pins
  pinMode(STATUS_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(VIBRATOR_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(PULSE_FADE, OUTPUT);
  pinMode(PULSE_BLINK, OUTPUT);
  
  // Initialize I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  
  // Initialize display
  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_ncenB08_tr);
  display.drawStr(0, 15, "LifeLink Starting...");
  display.sendBuffer();
  
  // Load configuration
  loadConfiguration();
  
  // Initialize sensors
  initializeSensors();
  
  // Initialize network
  initializeNetwork();
  
  // Show startup complete
  showStartupComplete();
  
  Serial.println(F("=== ESP32-1 Initialization Complete ==="));
}

void loop() {
  unsigned long currentTime = millis();
  
  // Handle button press
  handleButton();
  
  // Handle display timeout
  handleDisplayTimeout(currentTime);
  
  // Handle WiFi connection
  handleWiFiConnection();
  
  // Read sensors periodically
  if (currentTime - lastSensorRead >= SENSOR_READ_INTERVAL) {
    readAllSensors();
    lastSensorRead = currentTime;
  }
  
  // Update display if on
  if (displayOn && currentTime - lastDisplayUpdate >= 1000) {
    updateDisplay();
    lastDisplayUpdate = currentTime;
  }
  
  // Send data to server
  if (serverConnected && currentTime - lastServerUpdate >= SENSOR_READ_INTERVAL) {
    sendDataToServer();
    lastServerUpdate = currentTime;
  }
  
  // Handle web server requests (for setup mode)
  if (setupMode) {
    dnsServer.processNextRequest();
    server.handleClient();
  }
  
  // Heartbeat LED
  if (currentTime - lastHeartbeat >= HEARTBEAT_INTERVAL) {
    digitalWrite(STATUS_LED, !digitalRead(STATUS_LED));
    lastHeartbeat = currentTime;
  }
  
  // Small delay to prevent watchdog issues
  delay(10);
}

void loadConfiguration() {
  Serial.println(F("Loading configuration..."));
  
  // Load basic config
  config.deviceId = preferences.getString("deviceId", "");
  config.deviceName = preferences.getString("deviceName", DEVICE_NAME);
  config.homeWifiSSID = preferences.getString("wifiSSID", "");
  config.homeWifiPassword = preferences.getString("wifiPass", "");
  config.serverURL = preferences.getString("serverURL", "http://192.168.1.100:3000");
  config.isConfigured = preferences.getBool("configured", false);
  
  // Generate device ID from MAC if not set
  if (config.deviceId.length() == 0) {
    config.macAddress = WiFi.macAddress();
    config.deviceId = "ESP32-1-" + config.macAddress.substring(9);
    config.deviceId.replace(":", "");
    preferences.putString("deviceId", config.deviceId);
  }
  
  config.apiKey = config.macAddress; // Using MAC as API key for simplicity
  
  // Load user info
  config.fullName = preferences.getString("fullName", "");
  config.emergencyContactName = preferences.getString("emergName", "");
  config.emergencyContactPhone = preferences.getString("emergPhone", "");
  config.hospitalName = preferences.getString("hospitalName", "");
  config.hospitalPhone = preferences.getString("hospitalPhone", "");
  
  // Load thresholds
  config.minHeartRate = preferences.getFloat("minHR", 50.0);
  config.maxHeartRate = preferences.getFloat("maxHR", 120.0);
  config.minSpO2 = preferences.getFloat("minSpO2", 95.0);
  config.minTemperature = preferences.getFloat("minTemp", 35.5);
  config.maxTemperature = preferences.getFloat("maxTemp", 38.5);
  config.batteryLowThreshold = preferences.getInt("lowBatt", 15);
  
  // Load feature flags
  config.fallDetectionEnabled = preferences.getBool("fallDetect", true);
  config.heartRateMonitoringEnabled = preferences.getBool("heartRate", true);
  config.temperatureMonitoringEnabled = preferences.getBool("tempMon", true);
  config.ecgMonitoringEnabled = preferences.getBool("ecgMon", false);
  config.buzzerEnabled = preferences.getBool("buzzer", true);
  config.vibratorEnabled = preferences.getBool("vibrator", true);
  
  Serial.println("Device ID: " + config.deviceId);
  Serial.println("Configured: " + String(config.isConfigured ? "Yes" : "No"));
}

void saveConfiguration() {
  Serial.println(F("Saving configuration..."));
  
  preferences.putString("deviceName", config.deviceName);
  preferences.putString("wifiSSID", config.homeWifiSSID);
  preferences.putString("wifiPass", config.homeWifiPassword);
  preferences.putString("serverURL", config.serverURL);
  preferences.putBool("configured", config.isConfigured);
  
  preferences.putString("fullName", config.fullName);
  preferences.putString("emergName", config.emergencyContactName);
  preferences.putString("emergPhone", config.emergencyContactPhone);
  preferences.putString("hospitalName", config.hospitalName);
  preferences.putString("hospitalPhone", config.hospitalPhone);
  
  preferences.putFloat("minHR", config.minHeartRate);
  preferences.putFloat("maxHR", config.maxHeartRate);
  preferences.putFloat("minSpO2", config.minSpO2);
  preferences.putFloat("minTemp", config.minTemperature);
  preferences.putFloat("maxTemp", config.maxTemperature);
  preferences.putInt("lowBatt", config.batteryLowThreshold);
  
  preferences.putBool("fallDetect", config.fallDetectionEnabled);
  preferences.putBool("heartRate", config.heartRateMonitoringEnabled);
  preferences.putBool("tempMon", config.temperatureMonitoringEnabled);
  preferences.putBool("ecgMon", config.ecgMonitoringEnabled);
  preferences.putBool("buzzer", config.buzzerEnabled);
  preferences.putBool("vibrator", config.vibratorEnabled);
  
  Serial.println(F("Configuration saved."));
}

void initializeSensors() {
  Serial.println(F("Initializing sensors..."));
  
  // Initialize temperature sensor
  tempSensor.begin();
  tempSensor.setResolution(TEMPERATURE_PRECISION);
  Serial.println(F("DS18B20 temperature sensor initialized"));
  
  // Initialize MAX30110
  if (particleSensor.begin() == false) {
    Serial.println(F("MAX30110 not found"));
  } else {
    particleSensor.setup();
    particleSensor.setPulseAmplitudeRed(0x0A);
    particleSensor.setPulseAmplitudeGreen(0);
    Serial.println(F("MAX30110 heart rate sensor initialized"));
  }
  
  // Initialize BMP180
  if (!bmp.begin()) {
    Serial.println(F("BMP180 not found"));
  } else {
    Serial.println(F("BMP180 pressure sensor initialized"));
  }
  
  // Initialize accelerometer (analog readings)
  Serial.println(F("GY-61 accelerometer initialized"));
  
  // Initialize ECG if enabled
  if (config.ecgMonitoringEnabled) {
    pinMode(ECG_LO_PLUS, INPUT);
    pinMode(ECG_LO_MINUS, INPUT);
    Serial.println(F("AD8232 ECG sensor initialized"));
  }
  
  Serial.println(F("All sensors initialized"));
}

void initializeNetwork() {
  Serial.println(F("Initializing network..."));
  
  // Get MAC address
  config.macAddress = WiFi.macAddress();
  Serial.println("MAC Address: " + config.macAddress);
  
  if (config.isConfigured && config.homeWifiSSID.length() > 0) {
    // Try to connect to configured WiFi
    connectToWiFi();
  } else {
    // Start setup mode
    startSetupMode();
  }
}

void connectToWiFi() {
  Serial.println("Connecting to WiFi: " + config.homeWifiSSID);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(config.homeWifiSSID.c_str(), config.homeWifiPassword.c_str());
  
  wifiRetryCount = 0;
  while (WiFi.status() != WL_CONNECTED && wifiRetryCount < MAX_WIFI_RETRY) {
    delay(1000);
    Serial.print(".");
    wifiRetryCount++;
    
    // Update display during connection
    display.clearBuffer();
    display.setFont(u8g2_font_ncenB08_tr);
    display.drawStr(0, 15, "Connecting WiFi...");
    display.drawStr(0, 35, ("Attempt: " + String(wifiRetryCount)).c_str());
    display.sendBuffer();
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected!");
    Serial.println("IP address: " + WiFi.localIP().toString());
    Serial.println("Signal strength: " + String(WiFi.RSSI()) + " dBm");
    
    serverConnected = true;
    
    // Initialize NTP
    timeClient.begin();
    timeClient.update();
    
    // Test server connection
    testServerConnection();
    
  } else {
    Serial.println();
    Serial.println(F("WiFi connection failed, starting setup mode"));
    startSetupMode();
  }
}

void startSetupMode() {
  Serial.println(F("Starting setup mode..."));
  setupMode = true;
  
  // Start Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  
  Serial.println("Access Point started");
  Serial.println("SSID: " + String(AP_SSID));
  Serial.println("Password: " + String(AP_PASSWORD));
  Serial.println("IP: " + WiFi.softAPIP().toString());
  
  // Start DNS server for captive portal
  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
  
  // Setup web server routes
  setupWebServer();
  server.begin();
  
  // Show setup instructions on display
  showSetupInstructions();
}

// All functions are implemented in ESP32-1_functions.ino to avoid code duplication
