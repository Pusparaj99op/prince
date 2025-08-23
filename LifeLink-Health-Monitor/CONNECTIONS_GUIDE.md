# 🩺 LifeLink Health Monitor - Complete Connection Guide

<div align="center">

![LifeLink Health Monitor](https://img.shields.io/badge/LifeLink-Health%20Monitor-blue?style=for-the-badge&logo=heart&logoColor=white)
![ESP32](https://img.shields.io/badge/ESP32-IoT%20Device-red?style=for-the-badge&logo=espressif)
![Node.js](https://img.shields.io/badge/Node.js-Backend-green?style=for-the-badge&logo=node.js)
![MongoDB](https://img.shields.io/badge/MongoDB-Database-darkgreen?style=for-the-badge&logo=mongodb)
![React](https://img.shields.io/badge/Frontend-Dashboard-blue?style=for-the-badge&logo=react)

**A comprehensive IoT health monitoring system with dual ESP32 devices, real-time web dashboard, and emergency alert system.**

</div>

---

## 📋 Table of Contents

1. [🏗️ System Architecture Overview](#-system-architecture-overview)
2. [⚡ Hardware Requirements](#-hardware-requirements)
3. [🔌 ESP32-1 Wiring Diagram (Health Sensors)](#-esp32-1-wiring-diagram-health-sensors)
4. [📍 ESP32-2 Wiring Diagram (Location & Communication)](#-esp32-2-wiring-diagram-location--communication)
5. [💻 Software Setup](#-software-setup)
6. [🌐 Network Configuration](#-network-configuration)
7. [📤 How to Upload Code to ESP32](#-how-to-upload-code-to-esp32)
8. [🎯 Testing & Verification](#-testing--verification)
9. [🚨 Troubleshooting Guide](#-troubleshooting-guide)
10. [📱 Mobile App Integration](#-mobile-app-integration)

---

## 🏗️ System Architecture Overview

```mermaid
graph TB
    subgraph "ESP32 Devices"
        ESP1["ESP32-1<br/>🩺 Health Monitor<br/>• Heart Rate (MAX30110)<br/>• Temperature (DS18B20)<br/>• Fall Detection (GY-61)<br/>• Blood Oxygen (SpO2)<br/>• ECG (AD8232)<br/>• OLED Display"]
        ESP2["ESP32-2<br/>📍 Location & Comm<br/>• GPS (NEO-6M)<br/>• GSM/GPRS (SIM800L)<br/>• SD Card Logging<br/>• Emergency Button<br/>• Backup Communication"]
    end

    subgraph "Network Layer"
        WiFi[📶 WiFi Network]
        GSM[📶 GSM Network]
        BT[🔵 Bluetooth]
    end

    subgraph "Backend Services"
        Server[🖥️ Node.js Server<br/>Port: 3000]
        DB[(🗄️ MongoDB<br/>Database)]
        Socket[⚡ Socket.io<br/>Real-time Data]
    end

    subgraph "Frontend Applications"
        Web[🌐 Web Dashboard<br/>Real-time Monitoring]
        Mobile[📱 Mobile App<br/>(Optional)]
        Setup[⚙️ Device Setup Portal]
    end

    subgraph "External Services"
        SMS[📱 SMS Alerts]
        Email[📧 Email Notifications]
        Maps[🗺️ Google Maps<br/>Location Services]
    end

    ESP1 -.->|WiFi/Bluetooth| WiFi
    ESP2 -.->|WiFi/Bluetooth| WiFi
    ESP2 -.->|GSM/GPRS| GSM
    ESP1 <-.->|Bluetooth| ESP2
    
    WiFi --> Server
    GSM --> Server
    Server <--> DB
    Server <--> Socket
    
    Socket --> Web
    Socket --> Mobile
    Server --> Setup
    
    Server --> SMS
    Server --> Email
    ESP2 --> Maps
```

---

## ⚡ Hardware Requirements

### 📦 **ESP32-1 (Primary Health Monitor) Components**

| Component | Model/Type | Quantity | Purpose | Price (₹) |
|-----------|------------|----------|---------|-----------|
| **Microcontroller** | ESP32 WROOM-32 | 1 | Main processing unit | 500 |
| **Heart Rate Sensor** | MAX30110 | 1 | Heart rate & SpO2 monitoring | 800 |
| **Temperature Sensor** | DS18B20 | 1 | Body temperature measurement | 150 |
| **Pulse Sensor** | XD-58C | 1 | Secondary pulse monitoring | 200 |
| **Accelerometer** | GY-61 (ADXL335) | 1 | Fall detection & motion tracking | 300 |
| **Pressure Sensor** | BMP180/BMP280 | 1 | Environmental monitoring | 250 |
| **ECG Sensor** | AD8232 | 1 | ECG monitoring (optional) | 600 |
| **Display** | 0.96" OLED (128x64) | 1 | Status display | 300 |
| **Buzzer** | Active Buzzer 5V | 1 | Audio alerts | 50 |
| **Vibrator Motor** | DC 3V | 1 | Haptic feedback | 100 |
| **Button** | Tactile Switch | 1 | User input | 20 |
| **Battery** | Li-Po 3.7V 2000mAh | 1 | Power supply | 400 |
| **Breadboard** | Half-size | 1 | Prototyping | 100 |
| **Jumper Wires** | M-M, M-F, F-F | 40 | Connections | 150 |
| **Resistors** | 330Ω, 1kΩ, 10kΩ | 10 | Current limiting | 50 |

### 📦 **ESP32-2 (Location & Communication) Components**

| Component | Model/Type | Quantity | Purpose | Price (₹) |
|-----------|------------|----------|---------|-----------|
| **Microcontroller** | ESP32 WROOM-32 | 1 | Main processing unit | 500 |
| **GPS Module** | NEO-6M-0-001 | 1 | Location tracking | 600 |
| **GSM Module** | SIM800L | 1 | Cellular communication | 800 |
| **SD Card Module** | MicroSD Adapter | 1 | Data logging | 150 |
| **MicroSD Card** | 16GB Class 10 | 1 | Storage | 200 |
| **Emergency Button** | Red Push Button | 1 | Emergency trigger | 30 |
| **Antenna** | GSM/GPS Antenna | 2 | Signal reception | 200 |
| **SIM Card** | Prepaid/Postpaid | 1 | Cellular connectivity | - |
| **Battery** | Li-Po 3.7V 3000mAh | 1 | Extended power supply | 500 |
| **Breadboard** | Half-size | 1 | Prototyping | 100 |
| **Jumper Wires** | M-M, M-F, F-F | 40 | Connections | 150 |

### 💻 **Software & Development Tools**

| Tool | Purpose | Cost |
|------|---------|------|
| **Arduino IDE** | ESP32 programming | Free |
| **VS Code** | Code editing | Free |
| **Node.js** | Backend runtime | Free |
| **MongoDB** | Database | Free |
| **Git** | Version control | Free |

**💰 Total Estimated Cost: ₹6,000 - ₹8,000**

---

## 🔌 ESP32-1 Wiring Diagram (Health Sensors)

### 🎯 **Pin Configuration**

```
ESP32-1 Pin Mapping:
┌─────────────────────────────────────────────────────────────┐
│                      ESP32 WROOM-32                        │
│  ┌─────┐                                        ┌─────┐    │
│  │ USB │                                        │ ANT │    │
│  └─────┘                                        └─────┘    │
│                                                             │
│  GPIO Pins:                                                 │
│  ├─ GPIO 2  ──► Status LED                                  │
│  ├─ GPIO 4  ──► DS18B20 (Temperature)                      │
│  ├─ GPIO 5  ──► Pulse Fade LED                             │
│  ├─ GPIO 19 ──► Pulse Blink LED                            │
│  ├─ GPIO 21 ──► SDA (I2C - OLED, MAX30110, BMP180)        │
│  ├─ GPIO 22 ──► SCL (I2C - OLED, MAX30110, BMP180)        │
│  ├─ GPIO 25 ──► Buzzer                                     │
│  ├─ GPIO 26 ──► Vibrator Motor                             │
│  ├─ GPIO 27 ──► Tactile Button                             │
│  ├─ GPIO 32 ──► Accelerometer Y-axis                       │
│  ├─ GPIO 33 ──► Accelerometer Z-axis                       │
│  ├─ GPIO 34 ──► Pulse Sensor Input                         │
│  ├─ GPIO 35 ──► Accelerometer X-axis                       │
│  ├─ GPIO 36 ──► ECG Input (AD8232)                         │
│  ├─ GPIO 37 ──► ECG LO+ (AD8232)                           │
│  ├─ GPIO 38 ──► ECG LO- (AD8232)                           │
│  └─ A0      ──► Battery Voltage Monitor                     │
└─────────────────────────────────────────────────────────────┘
```

### 🔗 **Detailed Connection Table**

| **ESP32 Pin** | **Component** | **Component Pin** | **Function** | **Notes** |
|---------------|---------------|-------------------|--------------|-----------|
| **Power Connections** |
| 3.3V | MAX30110, BMP180, OLED | VCC | Power supply | 3.3V regulated |
| 5V | Buzzer, Vibrator | VCC | Power supply | 5V from USB/Battery |
| GND | All components | GND | Ground reference | Common ground |
| **I2C Bus (Shared)** |
| GPIO 21 (SDA) | MAX30110, BMP180, OLED | SDA | I2C Data | Pull-up resistors needed |
| GPIO 22 (SCL) | MAX30110, BMP180, OLED | SCL | I2C Clock | Pull-up resistors needed |
| **Temperature Sensor** |
| GPIO 4 | DS18B20 | Data | Temperature data | OneWire protocol |
| **Pulse Sensors** |
| GPIO 34 | XD-58C Pulse Sensor | Signal | Analog pulse data | ADC input |
| GPIO 5 | XD-58C Pulse Sensor | LED- | Fade LED control | PWM output |
| GPIO 19 | XD-58C Pulse Sensor | LED+ | Blink LED control | PWM output |
| **Accelerometer (Analog)** |
| GPIO 35 | GY-61 (ADXL335) | X-axis | X acceleration | ADC input |
| GPIO 32 | GY-61 (ADXL335) | Y-axis | Y acceleration | ADC input |
| GPIO 33 | GY-61 (ADXL335) | Z-axis | Z acceleration | ADC input |
| **ECG Sensor (Optional)** |
| GPIO 36 | AD8232 | Output | ECG signal | ADC input |
| GPIO 37 | AD8232 | LO+ | Lead-off detect + | Digital input |
| GPIO 38 | AD8232 | LO- | Lead-off detect - | Digital input |
| **User Interface** |
| GPIO 25 | Active Buzzer | Signal | Audio alerts | PWM/Digital |
| GPIO 26 | Vibrator Motor | + | Haptic feedback | PWM/Digital |
| GPIO 27 | Tactile Button | Signal | User input | Pull-up enabled |
| **System Status** |
| GPIO 2 | Status LED | Anode | System heartbeat | Built-in LED |
| A0 | Voltage Divider | Output | Battery monitoring | ADC input |

### 🔧 **Wiring Instructions**

#### **Step 1: Power Distribution**
```
Battery Management:
┌─────────────┐    ┌─────────────┐    ┌─────────────┐
│  Li-Po      │────│  ESP32      │────│  Components │
│  3.7V       │    │  VIN → 5V   │    │     5V      │
│  2000mAh    │    │  3.3V → 3.3V│    │    3.3V     │
└─────────────┘    └─────────────┘    └─────────────┘
```

#### **Step 2: I2C Bus Setup**
```
I2C Bus Configuration (Pull-up resistors required):
                    3.3V
                     │
                   4.7kΩ  4.7kΩ
                     │     │
ESP32 GPIO21 (SDA) ──┴─────┼───── MAX30110/BMP180/OLED (SDA)
ESP32 GPIO22 (SCL) ────────┴───── MAX30110/BMP180/OLED (SCL)
```

#### **Step 3: Analog Sensors**
```
Temperature Sensor (DS18B20):
ESP32 GPIO4 ────── Data ────── DS18B20
                    │
                  4.7kΩ (Pull-up to 3.3V)

Accelerometer (GY-61):
ESP32 GPIO35 ────── X-axis ────── GY-61
ESP32 GPIO32 ────── Y-axis ────── GY-61  
ESP32 GPIO33 ────── Z-axis ────── GY-61
```

---

## 📍 ESP32-2 Wiring Diagram (Location & Communication)

### 🎯 **Pin Configuration**

```
ESP32-2 Pin Mapping:
┌─────────────────────────────────────────────────────────────┐
│                      ESP32 WROOM-32                        │
│  ┌─────┐                                        ┌─────┐    │
│  │ USB │                                        │ ANT │    │
│  └─────┘                                        └─────┘    │
│                                                             │
│  GPIO Pins:                                                 │
│  ├─ GPIO 0  ──► Emergency Button                            │
│  ├─ GPIO 2  ──► Status LED                                  │
│  ├─ GPIO 5  ──► SD Card CS                                  │
│  ├─ GPIO 16 ──► GPS TX                                      │
│  ├─ GPIO 17 ──► GPS RX                                      │
│  ├─ GPIO 18 ──► SD Card SCK                                 │
│  ├─ GPIO 19 ──► SD Card MISO                                │
│  ├─ GPIO 23 ──► SD Card MOSI                                │
│  ├─ GPIO 25 ──► GPS Power Control                           │
│  ├─ GPIO 26 ──► GSM TX                                      │
│  ├─ GPIO 27 ──► GSM RX                                      │
│  ├─ GPIO 33 ──► GSM Power Control                           │
│  └─ GPIO 34 ──► Battery Voltage Monitor                     │
└─────────────────────────────────────────────────────────────┘
```

### 🔗 **Detailed Connection Table**

| **ESP32 Pin** | **Component** | **Component Pin** | **Function** | **Notes** |
|---------------|---------------|-------------------|--------------|-----------|
| **Power Connections** |
| 3.3V | GPS NEO-6M | VCC | Power supply | 3.3V regulated |
| 5V | SIM800L | VCC | Power supply | Requires 5V/2A |
| GND | All components | GND | Ground reference | Common ground |
| **GPS Module (NEO-6M)** |
| GPIO 16 | NEO-6M GPS | RX | GPS UART TX | SoftwareSerial |
| GPIO 17 | NEO-6M GPS | TX | GPS UART RX | SoftwareSerial |
| GPIO 25 | NEO-6M GPS | Enable | Power control | Optional |
| **GSM Module (SIM800L)** |
| GPIO 26 | SIM800L | RX | GSM UART TX | SoftwareSerial |
| GPIO 27 | SIM800L | TX | GSM UART RX | SoftwareSerial |
| GPIO 33 | SIM800L | PWR | Power control | Pull-up/down |
| **SD Card Module** |
| GPIO 5 | SD Card | CS | Chip Select | SPI |
| GPIO 18 | SD Card | SCK | SPI Clock | SPI |
| GPIO 19 | SD Card | MISO | Master In Slave Out | SPI |
| GPIO 23 | SD Card | MOSI | Master Out Slave In | SPI |
| **User Interface** |
| GPIO 0 | Emergency Button | Signal | Emergency trigger | Pull-up enabled |
| GPIO 2 | Status LED | Anode | System status | Built-in LED |
| **System Monitoring** |
| GPIO 34 | Voltage Divider | Output | Battery monitoring | ADC input |

### 🔧 **Wiring Instructions**

#### **Step 1: GPS Module Connection**
```
NEO-6M GPS Module:
┌─────────────┐    ┌─────────────┐
│    ESP32    │    │   NEO-6M    │
│             │    │             │
│  GPIO 16 ───┼────┼─── RX       │
│  GPIO 17 ───┼────┼─── TX       │
│  GPIO 25 ───┼────┼─── EN       │
│     3.3V ───┼────┼─── VCC      │
│      GND ───┼────┼─── GND      │
└─────────────┘    └─────────────┘
```

#### **Step 2: GSM Module Connection**
```
SIM800L GSM Module (Power Requirements: 5V, 2A):
┌─────────────┐    ┌─────────────┐
│    ESP32    │    │   SIM800L   │
│             │    │             │
│  GPIO 26 ───┼────┼─── RX       │
│  GPIO 27 ───┼────┼─── TX       │
│  GPIO 33 ───┼────┼─── PWR      │
│      5V  ───┼────┼─── VCC      │
│     GND  ───┼────┼─── GND      │
└─────────────┘    └─────────────┘

⚠️  IMPORTANT: SIM800L requires stable 5V/2A power supply
```

#### **Step 3: SD Card Module**
```
MicroSD Card Module:
┌─────────────┐    ┌─────────────┐
│    ESP32    │    │   SD Card   │
│             │    │             │
│  GPIO 5  ───┼────┼─── CS       │
│  GPIO 18 ───┼────┼─── SCK      │
│  GPIO 19 ───┼────┼─── MISO     │
│  GPIO 23 ───┼────┼─── MOSI     │
│    3.3V  ───┼────┼─── VCC      │
│     GND  ───┼────┼─── GND      │
└─────────────┘    └─────────────┘
```

---

## 💻 Software Setup

### 🛠️ **Development Environment Setup**

#### **1. Install Arduino IDE**

```bash
# Download Arduino IDE from official website
# https://www.arduino.cc/en/software

# Or use Windows Package Manager
winget install Arduino.Arduino
```

#### **2. ESP32 Board Package Installation**

1. Open Arduino IDE
2. Go to **File → Preferences**
3. Add ESP32 board URL in **Additional Board Manager URLs**:
   ```
   https://dl.espressif.com/dl/package_esp32_index.json
   ```
4. Go to **Tools → Board → Board Manager**
5. Search for "ESP32" and install **ESP32 by Espressif Systems**
6. Select **ESP32 Dev Module** from **Tools → Board**

#### **3. Required Libraries Installation**

**For ESP32-1 (Health Monitor):**
```cpp
// Install these libraries through Arduino IDE Library Manager
#include <WiFi.h>                  // Built-in
#include <WebServer.h>             // Built-in
#include <ArduinoJson.h>           // bblanchon/ArduinoJson
#include <OneWire.h>               // PaulStoffregen/OneWire
#include <DallasTemperature.h>     // milesburton/DallasTemperature
#include <U8g2lib.h>              // olikraus/U8g2
#include <MAX30105.h>             // sparkfun/MAX30105
#include <Adafruit_BMP085.h>      // adafruit/Adafruit BMP085
#include <Preferences.h>          // Built-in
```

**For ESP32-2 (Location & Communication):**
```cpp
// Install these libraries through Arduino IDE Library Manager
#include <WiFi.h>                  // Built-in
#include <ArduinoJson.h>           // bblanchon/ArduinoJson
#include <SoftwareSerial.h>        // Built-in
#include <TinyGPS++.h>            // mikalhart/TinyGPSPlus
#include <SD.h>                   // Built-in
#include <BluetoothSerial.h>      // Built-in
#include <Preferences.h>          // Built-in
```

#### **4. Backend Server Setup**

**Prerequisites:**
```bash
# Install Node.js (v16 or higher)
# Download from: https://nodejs.org/

# Install MongoDB
# Download from: https://www.mongodb.com/try/download/community

# Verify installations
node --version
npm --version
mongod --version
```

**Server Installation:**
```bash
# Navigate to Web-Server directory
cd LifeLink-Health-Monitor/Web-Server

# Install dependencies
npm install

# Create environment file
copy env-template.txt .env

# Edit .env file with your configuration:
# PORT=3000
# MONGODB_URI=mongodb://localhost:27017/lifelink-health-monitor
# JWT_SECRET=your-secret-key-here
# NODE_ENV=development
```

**Start Services:**
```bash
# Start MongoDB (in separate terminal)
mongod

# Start the web server
npm start
```

---

## 🌐 Network Configuration

### 📶 **WiFi Setup**

#### **ESP32 WiFi Configuration:**
```cpp
// WiFi credentials in code
const char* ssid = "YourWiFiName";
const char* password = "YourWiFiPassword";

// Or use captive portal for dynamic setup
WiFi.softAP("LifeLink-Setup", "lifelink2024");
```

#### **Server Network Configuration:**
```javascript
// Web server configuration
const PORT = process.env.PORT || 3000;
const HOST = process.env.SERVER_HOST || 'localhost';

// For local network access, use your computer's IP
// Find your IP: ipconfig (Windows) or ifconfig (Linux/Mac)
const SERVER_URL = "http://192.168.1.100:3000"; // Replace with your IP
```

### 📱 **GSM/GPRS Configuration**

#### **SIM800L Setup:**
```cpp
// APN settings (India - Airtel example)
String apn = "airtelgprs.com";
String username = "";  // Usually empty
String password = "";  // Usually empty

// For Jio
String apn = "jionet";

// For Vi (Vodafone Idea)
String apn = "vi";
```

#### **SMS Configuration:**
```cpp
// Emergency contact setup
String emergencyPhone = "+919876543210";
String hospitalPhone = "+911234567890";
```

---

## 📤 How to Upload Code to ESP32

### 🔧 **Hardware Preparation**

#### **Step 1: ESP32 Connection**
1. **Connect ESP32 to computer via USB cable**
2. **Install CH340/CP2102 drivers** (if needed)
3. **Check COM port** in Device Manager (Windows)

#### **Step 2: Arduino IDE Configuration**
```
Board Settings:
├─ Board: "ESP32 Dev Module"
├─ CPU Frequency: "240MHz (WiFi/BT)"
├─ Flash Frequency: "80MHz"
├─ Flash Mode: "QIO"
├─ Flash Size: "4MB"
├─ Partition Scheme: "Default 4MB with spiffs"
├─ Core Debug Level: "None"
├─ PSRAM: "Disabled"
└─ Port: "COM3" (or your port)
```

### 📋 **Upload Process**

#### **For ESP32-1 (Health Monitor):**

**Step 1: Open the sketch**
```
File → Open → ESP32-1.ino
```

**Step 2: Configure device settings**
```cpp
// Edit these lines in ESP32-1.ino
#define AP_SSID "LifeLink-Primary"
#define AP_PASSWORD "lifelink2024"

// Server URL (replace with your computer's IP)
config.serverURL = "http://192.168.1.100:3000";
```

**Step 3: Compile and upload**
```
1. Click "Verify" button (✓) to compile
2. Fix any compilation errors
3. Click "Upload" button (→) to flash
4. Wait for upload complete message
5. Open Serial Monitor (Ctrl+Shift+M)
6. Set baud rate to 115200
7. Reset ESP32 to see boot messages
```

#### **For ESP32-2 (Location & Communication):**

**Step 1: Open the sketch**
```
File → Open → ESP32-2.ino
```

**Step 2: Configure device settings**
```cpp
// Edit these lines in ESP32-2.ino
config.serverURL = "http://192.168.1.100:3000";
config.emergencyContactPhone = "+919876543210";
config.gsmAPN = "airtelgprs.com";  // Your operator APN
```

**Step 3: Compile and upload**
```
Same process as ESP32-1
```

### 🔧 **Troubleshooting Upload Issues**

| **Issue** | **Solution** |
|-----------|--------------|
| **ESP32 not detected** | • Check USB cable<br/>• Install drivers<br/>• Try different USB port |
| **Compilation errors** | • Install missing libraries<br/>• Check Arduino IDE version<br/>• Verify board selection |
| **Upload timeout** | • Hold BOOT button during upload<br/>• Check baud rate (115200)<br/>• Try lower upload speed |
| **Permission denied** | • Close Serial Monitor<br/>• Check if port is in use<br/>• Run IDE as administrator |

---

## 🎯 Testing & Verification

### ✅ **System Testing Checklist**

#### **ESP32-1 Testing:**
```
Hardware Tests:
☐ Power on - Status LED blinks
☐ OLED display shows "LifeLink Starting"
☐ WiFi connection successful
☐ Heart rate sensor detection
☐ Temperature sensor reading
☐ Accelerometer data
☐ Buzzer and vibrator test
☐ Button press response

Software Tests:
☐ Captive portal access (if no WiFi)
☐ Device configuration save
☐ Server connection test
☐ Data transmission to server
☐ Real-time dashboard updates
```

#### **ESP32-2 Testing:**
```
Hardware Tests:
☐ Power on - Status LED blinks
☐ GPS module initialization
☐ GPS coordinates acquisition
☐ SD card mount successful
☐ GSM module connection
☐ SIM card detection
☐ Emergency button test

Software Tests:
☐ Location data logging
☐ WiFi data transmission
☐ GSM/GPRS backup communication
☐ Emergency SMS sending
☐ SD card data logging
☐ Bluetooth command interface
```

#### **Web Dashboard Testing:**
```
Frontend Tests:
☐ Login page accessibility
☐ User registration process
☐ Dashboard real-time updates
☐ Device status monitoring
☐ Alert notifications
☐ Historical data visualization
☐ Mobile responsive design

Backend Tests:
☐ MongoDB connection
☐ API endpoints response
☐ WebSocket real-time data
☐ User authentication
☐ Device registration
☐ Data storage and retrieval
```

### 📊 **Performance Monitoring**

#### **ESP32 Performance Metrics:**
```cpp
// Add this to your loop() function for monitoring
void printSystemStats() {
  Serial.println("=== System Performance ===");
  Serial.println("Free Heap: " + String(ESP.getFreeHeap()) + " bytes");
  Serial.println("Uptime: " + String(millis()/1000) + " seconds");
  Serial.println("WiFi RSSI: " + String(WiFi.RSSI()) + " dBm");
  Serial.println("Battery: " + String(batteryLevel) + "%");
  Serial.println("========================");
}
```

#### **Server Performance Monitoring:**
```javascript
// Add to server.js for monitoring
setInterval(() => {
  console.log('=== Server Stats ===');
  console.log('Memory:', process.memoryUsage());
  console.log('Uptime:', process.uptime(), 'seconds');
  console.log('Connected clients:', io.engine.clientsCount);
  console.log('==================');
}, 60000); // Every minute
```

---

## 🚨 Troubleshooting Guide

### ⚠️ **Common Issues & Solutions**

#### **ESP32 Issues:**

| **Problem** | **Symptoms** | **Solution** |
|-------------|--------------|--------------|
| **WiFi Connection Failed** | • No internet<br/>• Setup mode starts | • Check WiFi credentials<br/>• Verify network range<br/>• Check router settings |
| **Sensor Not Responding** | • No sensor data<br/>• Error messages | • Check wiring connections<br/>• Verify power supply<br/>• Test with multimeter |
| **GPS No Fix** | • Location invalid<br/>• No satellites | • Use outdoor location<br/>• Check antenna connection<br/>• Wait 5-10 minutes |
| **GSM Module Issues** | • No network registration<br/>• SMS failed | • Check SIM card<br/>• Verify APN settings<br/>• Check signal strength |
| **Server Connection Lost** | • Data not updating<br/>• HTTP errors | • Check server status<br/>• Verify IP address<br/>• Check firewall settings |

#### **Server Issues:**

| **Problem** | **Symptoms** | **Solution** |
|-------------|--------------|--------------|
| **MongoDB Connection Failed** | • Server won't start<br/>• Database errors | • Start MongoDB service<br/>• Check connection string<br/>• Verify database permissions |
| **Port Already in Use** | • Server startup error<br/>• EADDRINUSE error | • Kill existing process<br/>• Change port number<br/>• Check running services |
| **Real-time Data Not Working** | • Dashboard not updating<br/>• WebSocket errors | • Check Socket.io connection<br/>• Verify client-server sync<br/>• Check browser console |
| **Authentication Issues** | • Login failures<br/>• Token errors | • Check JWT secret<br/>• Verify user credentials<br/>• Clear browser cache |

#### **Hardware Issues:**

| **Problem** | **Symptoms** | **Solution** |
|-------------|--------------|--------------|
| **Power Issues** | • Random resets<br/>• Brown-out detector | • Use adequate power supply<br/>• Check battery levels<br/>• Add decoupling capacitors |
| **I2C Communication Failed** | • Sensor initialization failed<br/>• Address conflicts | • Check pull-up resistors<br/>• Verify I2C addresses<br/>• Use I2C scanner code |
| **Analog Reading Noise** | • Fluctuating values<br/>• Incorrect readings | • Add filtering capacitors<br/>• Use stable references<br/>• Implement software filtering |

### 🔍 **Diagnostic Tools**

#### **ESP32 Debug Output:**
```cpp
// Enable debug output
#define DEBUG_MODE 1

#if DEBUG_MODE
  #define DEBUG_PRINT(x) Serial.print(x)
  #define DEBUG_PRINTLN(x) Serial.println(x)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
#endif

// Usage
DEBUG_PRINTLN("WiFi connecting...");
DEBUG_PRINT("Signal strength: ");
DEBUG_PRINTLN(WiFi.RSSI());
```

#### **Network Diagnostic Commands:**
```bash
# Test server connectivity
ping 192.168.1.100

# Check port availability
netstat -an | findstr :3000

# Test HTTP endpoints
curl http://192.168.1.100:3000/api/health

# Monitor MongoDB
mongo
show dbs
use lifelink-health-monitor
show collections
```

---

## 📱 Mobile App Integration

### 📲 **Bluetooth App Control**

#### **Commands Available:**
```
Bluetooth Commands:
├─ STATUS       → Get device status
├─ LOCATION     → Get GPS coordinates
├─ EMERGENCY    → Trigger emergency mode
├─ RESET_EMERGENCY → Clear emergency mode
└─ RESTART      → Reboot device
```

#### **Android App Development:**
```kotlin
// Kotlin code for Android app
class BluetoothManager {
    private val bluetoothAdapter: BluetoothAdapter? = BluetoothAdapter.getDefaultAdapter()
    
    fun connectToDevice(deviceAddress: String) {
        val device = bluetoothAdapter?.getRemoteDevice(deviceAddress)
        val socket = device?.createRfcommSocketToServiceRecord(UUID.fromString("00001101-0000-1000-8000-00805F9B34FB"))
        socket?.connect()
    }
    
    fun sendCommand(command: String) {
        // Send command to ESP32
        outputStream.write(command.toByteArray())
    }
}
```

### 🌐 **Web App Features**

#### **Dashboard Capabilities:**
- Real-time health monitoring
- Location tracking on maps
- Historical data visualization
- Alert management
- Device configuration
- User management
- Emergency notifications

#### **Mobile Web Optimization:**
```css
/* Responsive design for mobile */
@media (max-width: 768px) {
  .dashboard-container {
    grid-template-columns: 1fr;
    padding: 1rem;
  }
  
  .chart-container {
    min-height: 300px;
  }
  
  .vital-signs-grid {
    grid-template-columns: repeat(2, 1fr);
  }
}
```

---

## 🎉 Conclusion

Congratulations! You now have a complete guide to set up your **LifeLink Health Monitor System**. This comprehensive IoT solution provides:

### ✨ **Key Features Implemented:**
- **Real-time health monitoring** with multiple sensors
- **GPS location tracking** with emergency alerts
- **Dual communication** (WiFi + GSM backup)
- **Professional web dashboard** with live updates
- **Emergency notification system** via SMS and alerts
- **Data logging and analysis** capabilities
- **Mobile-responsive interface** for remote monitoring

### 🚀 **Next Steps:**
1. **Complete hardware assembly** following the wiring diagrams
2. **Upload firmware** to both ESP32 devices
3. **Set up the web server** and database
4. **Configure network settings** for your environment
5. **Test all functionality** using the verification checklist
6. **Deploy for production** use with proper enclosures

### 📞 **Support & Resources:**
- **GitHub Repository**: For latest code updates
- **Documentation**: Detailed API and usage guides
- **Community Forum**: Get help from other users
- **Issue Tracker**: Report bugs and request features

---

<div align="center">

### 💝 **Made with ❤️ for Healthcare Innovation**

**LifeLink Health Monitor - Connecting Technology with Care**

![Status](https://img.shields.io/badge/Status-Production%20Ready-brightgreen?style=for-the-badge)
![License](https://img.shields.io/badge/License-Educational-blue?style=for-the-badge)
![Version](https://img.shields.io/badge/Version-1.0.0-orange?style=for-the-badge)

</div>

---

*This project is developed for educational purposes as part of YCCE Hackathon. Please ensure proper medical supervision when using for actual health monitoring.*
