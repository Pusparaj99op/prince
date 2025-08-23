# LifeLink Health Monitor

A comprehensive IoT-based health monitoring system designed for YCCE Hackathon.

## 🚀 Project Overview

LifeLink is a wearable health monitoring system that combines multiple sensors with ESP32 microcontrollers to provide real-time health monitoring, emergency alerts, and location tracking.

## 🔧 Hardware Components

### ESP32-1 (Primary Health Monitor)
- **Sensors:**
  - DS18B20 - Waterproof temperature sensor
  - MAX30110 - Heart Rate and SpO2 sensor
  - Pulse Sensor XD-58C - Heart Rate monitoring
  - ACCELEROMETER GY-61 - Fall detection
  - BMP180 - Barometric Pressure/Temperature/Altitude
  - AD8232 - ECG monitoring (optional)

- **Output/Alert:**
  - HW-239A OLED Display
  - Buzzer for audio alerts
  - Vibrator motor for haptic feedback

### ESP32-2 (Location & Communication)
- **Modules:**
  - NEO-6M-0-001 GPS Module - Location tracking
  - SIM800L GSM Module - SMS alerts & backup communication
  - Micro SD Card Module - Data logging (optional)

### Additional Components
- Power Bank (5V 2A)
- 6x6x5mm Tactile Push Button Switch
- Arduino Nano (optional for additional controls)

## 🌐 Software Architecture

### Web Server (Node.js + Express.js)
- Real-time dashboard with Socket.io
- MongoDB database integration
- User authentication and management
- Email/SMS alert system
- Chart.js for data visualization

### ESP32 Firmware
- WiFi connectivity with fallback to GSM
- Captive portal for device setup
- Real-time sensor data collection
- Emergency detection algorithms
- Battery monitoring

## ✨ Key Features

- **Device Setup:** Captive portal with QR code for easy WiFi configuration
- **Health Monitoring:** Temperature, heart rate, SpO2, ECG, fall detection
- **Location Tracking:** GPS coordinates for emergency situations
- **Smart Alerts:** Configurable thresholds with email/SMS notifications
- **Data Visualization:** Real-time charts and historical data analysis
- **Emergency Response:** Automatic alerts to emergency contacts
- **Offline Capability:** SD card logging when connectivity is lost
- **Battery Management:** Low battery alerts and power optimization

## 🏗️ System Architecture

```
[ESP32-1] ──WiFi──┐
                  ├──> [Web Server] ──> [MongoDB]
[ESP32-2] ──GSM───┘           │
                              ├──> [Dashboard]
                              ├──> [SMS Service]
                              └──> [Email Service]
```

## 📁 Project Structure

```
LifeLink-Health-Monitor/
├── ESP32-Firmware/
│   ├── ESP32-1/          # Primary health monitoring firmware
│   └── ESP32-2/          # Location and communication firmware
├── Web-Server/
│   ├── public/           # Frontend assets
│   ├── routes/           # API routes
│   ├── models/           # Database models
│   └── middleware/       # Authentication middleware
└── Documentation/        # Setup guides and schematics
```

## 🚀 Getting Started

1. **Hardware Setup:** Connect sensors according to the wiring diagram
2. **Server Setup:** Install Node.js dependencies and configure MongoDB
3. **Firmware Upload:** Flash ESP32 firmware using Arduino IDE
4. **Device Configuration:** Connect to "Life Link" WiFi and configure device
5. **Dashboard Access:** Visit the web dashboard for monitoring

## 🔒 Security Features

- Device authentication via MAC address
- User login system for dashboard access
- Protected WiFi setup with password
- Data validation and sanitization

## 📊 Monitoring Parameters

- Body Temperature
- Heart Rate
- Blood Oxygen Saturation (SpO2)
- Electrocardiogram (ECG)
- Fall Detection
- Location Coordinates
- Battery Level
- Environmental Data (Pressure, Altitude)

## 🆘 Emergency Features

- Automatic fall detection
- Critical vital sign alerts
- GPS location sharing
- Multi-channel notifications (SMS, Email, Web)
- Emergency contact system

## 📈 Future Enhancements

- AI-powered predictive analytics
- Sleep pattern analysis
- Medication reminders
- Mesh networking between devices
- Advanced sensor fusion algorithms
- Telemedicine integration

## 👥 Contributors

Built for YCCE Hackathon - Educational Purpose Only

## 📄 License

This project is for educational purposes only.
