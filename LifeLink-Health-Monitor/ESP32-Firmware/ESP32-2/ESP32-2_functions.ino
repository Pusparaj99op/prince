// Continuation of ESP32-2 firmware functions

void ICACHE_FLASH_ATTR loadConfiguration() {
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
    config.deviceId = "ESP32-2-" + config.macAddress.substring(9);
    config.deviceId.replace(":", "");
    preferences.putString("deviceId", config.deviceId);
  } else {
    config.macAddress = WiFi.macAddress();
  }
  
  config.apiKey = config.macAddress; // Using MAC as API key for simplicity
  
  // Load user info
  config.fullName = preferences.getString("fullName", "");
  config.emergencyContactName = preferences.getString("emergName", "");
  config.emergencyContactPhone = preferences.getString("emergPhone", "");
  config.hospitalName = preferences.getString("hospitalName", "");
  config.hospitalPhone = preferences.getString("hospitalPhone", "");
  
  // Load GSM config
  config.gsmAPN = preferences.getString("gsmAPN", "airtelgprs.com");
  config.gsmUser = preferences.getString("gsmUser", "");
  config.gsmPassword = preferences.getString("gsmPass", "");
  
  // Load feature flags
  config.gpsEnabled = preferences.getBool("gpsEnabled", true);
  config.gsmEnabled = preferences.getBool("gsmEnabled", true);
  config.sdCardEnabled = preferences.getBool("sdEnabled", true);
  config.bluetoothEnabled = preferences.getBool("btEnabled", true);
  config.emergencySMSEnabled = preferences.getBool("emergSMS", true);
  
  Serial.println("Device ID: " + config.deviceId);
  Serial.println("Configured: " + String(config.isConfigured ? "Yes" : "No"));
}

void ICACHE_FLASH_ATTR saveConfiguration() {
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
  
  preferences.putString("gsmAPN", config.gsmAPN);
  preferences.putString("gsmUser", config.gsmUser);
  preferences.putString("gsmPass", config.gsmPassword);
  
  preferences.putBool("gpsEnabled", config.gpsEnabled);
  preferences.putBool("gsmEnabled", config.gsmEnabled);
  preferences.putBool("sdEnabled", config.sdCardEnabled);
  preferences.putBool("btEnabled", config.bluetoothEnabled);
  preferences.putBool("emergSMS", config.emergencySMSEnabled);
  
  Serial.println(F("Configuration saved."));
}

void initializeGPS() {
  if (!config.gpsEnabled) return;
  
  Serial.println(F("Initializing GPS..."));
  gpsSerial.begin(GPS_BAUD);
  
  // Wait for GPS to initialize
  delay(1000);
  
  // Send configuration commands to GPS module
  gpsSerial.println(F("$PMTK314,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0*28")); // Set output to RMC and GGA only
  delay(100);
  gpsSerial.println(F("$PMTK220,1000*1F")); // Set update rate to 1Hz
  delay(100);
  
  systemStatus.gpsConnected = true;
  Serial.println(F("GPS initialized"));
}

void initializeGSM() {
  if (!config.gsmEnabled) return;
  
  Serial.println(F("Initializing GSM..."));
  gsmSerial.begin(GSM_BAUD);
  
  // Wait for GSM module to initialize
  delay(5000);
  
  // Test AT command
  if (sendGSMCommand("AT", "OK", 5000)) {
    Serial.println(F("GSM module responding"));
    
    // Set text mode for SMS
    sendGSMCommand("AT+CMGF=1", "OK", 2000);
    
    // Enable network registration notifications
    sendGSMCommand("AT+CREG=1", "OK", 2000);
    
    // Check network registration
    checkGSMNetworkRegistration();
    
  } else {
    Serial.println(F("GSM module not responding"));
    systemStatus.gsmConnected = false;
  }
}

void initializeSDCard() {
  if (!config.sdCardEnabled) return;
  
  Serial.println(F("Initializing SD Card..."));
  
  SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  
  if (SD.begin(SD_CS_PIN)) {
    systemStatus.sdCardMounted = true;
    Serial.println(F("SD Card initialized"));
    
    // Create data directory if it doesn't exist
    if (!SD.exists("/data")) {
      SD.mkdir("/data");
    }
    
    // Create today's log file
    createDailyLogFile();
    
  } else {
    systemStatus.sdCardMounted = false;
    Serial.println(F("SD Card initialization failed"));
  }
}

void initializeBluetooth() {
  if (!config.bluetoothEnabled) return;
  
  Serial.println(F("Initializing Bluetooth..."));
  SerialBT.begin(config.deviceName);
  Serial.println("Bluetooth device name: " + config.deviceName);
  Serial.println(F("Bluetooth initialized"));
}

void initializeWiFi() {
  Serial.println(F("Initializing WiFi..."));
  
  if (config.isConfigured && config.homeWifiSSID.length() > 0) {
    connectToWiFi();
  } else {
    Serial.println(F("WiFi not configured"));
    systemStatus.wifiConnected = false;
  }
}

void connectToWiFi() {
  Serial.println("Connecting to WiFi: " + config.homeWifiSSID);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(config.homeWifiSSID.c_str(), config.homeWifiPassword.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 10) {
    delay(1000);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected!");
    Serial.println("IP address: " + WiFi.localIP().toString());
    
    systemStatus.wifiConnected = true;
    systemStatus.wifiRSSI = WiFi.RSSI();
    
    // Initialize NTP
    timeClient.begin();
    timeClient.update();
    
    // Test server connection
    testServerConnection();
    
  } else {
    Serial.println();
    Serial.println(F("WiFi connection failed"));
    systemStatus.wifiConnected = false;
  }
}

void readGPSData() {
  if (!config.gpsEnabled || !systemStatus.gpsConnected) return;
  
  bool dataReceived = false;
  unsigned long startTime = millis();
  
  while (gpsSerial.available() > 0 && (millis() - startTime < 1000)) {
    if (gps.encode(gpsSerial.read())) {
      dataReceived = true;
    }
  }
  
  if (dataReceived && gps.location.isValid()) {
    locationData.latitude = gps.location.lat();
    locationData.longitude = gps.location.lng();
    locationData.altitude = gps.altitude.meters();
    locationData.speed = gps.speed.kmph();
    locationData.heading = gps.course.deg();
    locationData.satellites = gps.satellites.value();
    locationData.hdop = gps.hdop.hdop();
    locationData.valid = true;
    locationData.timestamp = timeClient.getEpochTime();
    
    if (locationData.timestamp == 0) {
      locationData.timestamp = millis() / 1000;
    }
    
    Serial.println(F("GPS data updated:"));
    Serial.println("Location: " + String(locationData.latitude, 6) + ", " + String(locationData.longitude, 6));
    Serial.println("Altitude: " + String(locationData.altitude) + "m");
    Serial.println("Speed: " + String(locationData.speed) + " km/h");
    Serial.println("Satellites: " + String(locationData.satellites));
    Serial.println("HDOP: " + String(locationData.hdop));
  } else {
    Serial.println(F("GPS data not valid"));
  }
}

void checkBatteryLevel() {
  int adcValue = analogRead(BATTERY_PIN);
  systemStatus.batteryVoltage = (adcValue / 4095.0) * 3.3 * 2; // Assuming voltage divider
  
  // Convert to percentage (assuming 3.0V to 4.2V range for Li-Po)
  systemStatus.batteryLevel = map(systemStatus.batteryVoltage * 100, 300, 420, 0, 100);
  systemStatus.batteryLevel = constrain(systemStatus.batteryLevel, 0, 100);
  
  // Low battery alert
  if (systemStatus.batteryLevel < 15 && config.emergencySMSEnabled) {
    sendEmergencySMS("Low battery alert: " + String(systemStatus.batteryLevel) + "%");
  }
}

void handleEmergencyButton(unsigned long currentTime) {
  if (digitalRead(EMERGENCY_BUTTON_PIN) == LOW) {
    if (!emergencyButtonPressed) {
      emergencyButtonPressed = true;
      emergencyButtonPressStart = currentTime;
    } else if (currentTime - emergencyButtonPressStart >= EMERGENCY_BUTTON_PRESS_TIME) {
      // Emergency button held for 3 seconds
      triggerEmergencyMode();
      emergencyButtonPressed = false; // Reset to prevent multiple triggers
    }
  } else {
    emergencyButtonPressed = false;
  }
}

void triggerEmergencyMode() {
  Serial.println(F("🚨 EMERGENCY MODE ACTIVATED 🚨"));
  systemStatus.emergencyMode = true;
  
  // Send emergency alert
  String emergencyMessage = "EMERGENCY ALERT! " + config.fullName + " has triggered emergency mode.";
  
  if (locationData.valid) {
    emergencyMessage += " Location: https://maps.google.com/?q=" + 
                       String(locationData.latitude, 6) + "," + 
                       String(locationData.longitude, 6);
  }
  
  // Send SMS alert
  if (config.emergencySMSEnabled && config.emergencyContactPhone.length() > 0) {
    sendEmergencySMS(emergencyMessage);
  }
  
  // Send to server if connected
  if (systemStatus.wifiConnected || systemStatus.gsmConnected) {
    sendEmergencyAlert(emergencyMessage);
  }
  
  // Log to SD card
  if (systemStatus.sdCardMounted) {
    logEmergencyToSDCard(emergencyMessage);
  }
}

void handleEmergencyMode() {
  // In emergency mode, send location updates every 30 seconds
  static unsigned long lastEmergencyUpdate = 0;
  
  if (millis() - lastEmergencyUpdate >= 30000) {
    if (locationData.valid) {
      String updateMessage = "Emergency location update: " + 
                            String(locationData.latitude, 6) + "," + 
                            String(locationData.longitude, 6);
      
      if (config.emergencySMSEnabled) {
        sendEmergencySMS(updateMessage);
      }
      
      if (systemStatus.wifiConnected || systemStatus.gsmConnected) {
        sendEmergencyAlert(updateMessage);
      }
    }
    
    lastEmergencyUpdate = millis();
  }
  
  // Flash LED rapidly in emergency mode
  digitalWrite(STATUS_LED_PIN, (millis() / 250) % 2);
}

bool ICACHE_FLASH_ATTR sendGSMCommand(String command, String expectedResponse, unsigned long timeout) {
  gsmSerial.println(command);
  
  String response = "";
  response.reserve(128); // Reserve memory to avoid fragmentation
  unsigned long startTime = millis();
  
  while (millis() - startTime < timeout) {
    while (gsmSerial.available()) {
      char c = gsmSerial.read();
      response += c;
      
      if (response.indexOf(expectedResponse) != -1) {
        return true;
      }
      
      // Limit response size to save memory
      if (response.length() > 100) {
        response = response.substring(50);
      }
    }
    delay(10);
  }
  
  Serial.println(F("GSM Command failed"));
  return false;
}

void checkGSMNetworkRegistration() {
  if (sendGSMCommand("AT+CREG?", "+CREG:", 10000)) {
    // Parse registration status
    String response = getGSMResponse("AT+CREG?", 5000);
    
    if (response.indexOf("0,1") != -1 || response.indexOf("0,5") != -1) {
      Serial.println(F("GSM registered on network"));
      systemStatus.gsmConnected = true;
      
      // Get signal strength
      getGSMSignalStrength();
      
    } else {
      Serial.println(F("GSM not registered on network"));
      systemStatus.gsmConnected = false;
    }
  }
}

void getGSMSignalStrength() {
  String response = getGSMResponse("AT+CSQ", 5000);
  
  if (response.length() > 0) {
    int startIndex = response.indexOf("+CSQ: ");
    if (startIndex != -1) {
      startIndex += 6;
      int commaIndex = response.indexOf(",", startIndex);
      if (commaIndex != -1) {
        String rssiStr = response.substring(startIndex, commaIndex);
        int rssi = rssiStr.toInt();
        
        // Convert RSSI to signal strength percentage
        systemStatus.gsmSignalStrength = map(rssi, 0, 31, 0, 100);
        Serial.println("GSM Signal Strength: " + String(systemStatus.gsmSignalStrength) + "%");
      }
    }
  }
}

String getGSMResponse(String command, unsigned long timeout) {
  gsmSerial.println(command);
  
  String response = "";
  unsigned long startTime = millis();
  
  while (millis() - startTime < timeout) {
    while (gsmSerial.available()) {
      response += (char)gsmSerial.read();
    }
    delay(10);
  }
  
  return response;
}

void checkGSMConnection() {
  if (!config.gsmEnabled) return;
  
  if (sendGSMCommand("AT", "OK", 5000)) {
    if (!systemStatus.gsmConnected) {
      checkGSMNetworkRegistration();
    }
  } else {
    systemStatus.gsmConnected = false;
  }
}

bool sendEmergencySMS(String message) {
  if (!systemStatus.gsmConnected || config.emergencyContactPhone.length() == 0) {
    return false;
  }
  
  Serial.println("Sending SMS: " + message);
  
  // Set text mode
  if (!sendGSMCommand("AT+CMGF=1", "OK", 2000)) {
    return false;
  }
  
  // Set recipient
  String cmd = "AT+CMGS=\"" + config.emergencyContactPhone + "\"";
  gsmSerial.println(cmd);
  delay(1000);
  
  // Send message
  gsmSerial.print(message);
  delay(100);
  gsmSerial.write(26); // Ctrl+Z to send
  
  // Wait for confirmation
  return waitForGSMResponse("OK", 30000);
}

bool waitForGSMResponse(String expectedResponse, unsigned long timeout) {
  String response = "";
  unsigned long startTime = millis();
  
  while (millis() - startTime < timeout) {
    while (gsmSerial.available()) {
      response += (char)gsmSerial.read();
    }
    
    if (response.indexOf(expectedResponse) != -1) {
      return true;
    }
    delay(10);
  }
  
  return false;
}

void handleWiFiConnection(unsigned long currentTime) {
  if (!systemStatus.wifiConnected && config.isConfigured && 
      currentTime - lastWiFiRetry >= WIFI_RETRY_INTERVAL) {
    
    Serial.println(F("Retrying WiFi connection..."));
    connectToWiFi();
    lastWiFiRetry = currentTime;
  }
  
  if (systemStatus.wifiConnected && WiFi.status() != WL_CONNECTED) {
    systemStatus.wifiConnected = false;
    Serial.println(F("WiFi connection lost"));
  }
  
  if (systemStatus.wifiConnected) {
    systemStatus.wifiRSSI = WiFi.RSSI();
  }
}

void ICACHE_FLASH_ATTR sendDataToServer() {
  if (!systemStatus.wifiConnected) return;
  
  Serial.println(F("Sending location data to server..."));
  
  // Create JSON payload - reduced size to save memory
  DynamicJsonDocument doc(384);
  
  doc[F("deviceId")] = config.deviceId;
  doc[F("deviceName")] = config.deviceName;
  doc[F("timestamp")] = locationData.timestamp;
  
  // Location data (only if valid)
  if (locationData.valid) {
    JsonObject location = doc.createNestedObject(F("location"));
    location[F("lat")] = locationData.latitude;
    location[F("lon")] = locationData.longitude;
    location[F("alt")] = locationData.altitude;
    location[F("spd")] = locationData.speed;
  }
  
  // Essential device status only
  JsonObject device = doc.createNestedObject(F("device"));
  device[F("battery")] = systemStatus.batteryLevel;
  device[F("signal")] = systemStatus.wifiRSSI;
  device[F("uptime")] = systemStatus.uptime / 1000;
  
  // GPS status
  if (locationData.valid) {
    device[F("sats")] = locationData.satellites;
    device[F("hdop")] = locationData.hdop;
  }
  
  // Emergency flag
  if (systemStatus.emergencyMode) {
    doc[F("emergency")] = true;
  }
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  // Send HTTP POST request
  http.begin(config.serverURL + F("/api/data/sensor"));
  http.addHeader(F("Content-Type"), F("application/json"));
  http.addHeader(F("X-API-Key"), config.apiKey);
  http.addHeader(F("X-Device-ID"), config.deviceId);
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode > 0) {
    Serial.print(F("Server response: "));
    Serial.println(httpResponseCode);
    systemStatus.serverReachable = true;
  } else {
    Serial.print(F("Error sending data: "));
    Serial.println(httpResponseCode);
    systemStatus.serverReachable = false;
  }
  
  http.end();
}

void ICACHE_FLASH_ATTR sendDataViaGSM() {
  if (!systemStatus.gsmConnected) return;
  
  Serial.println(F("Sending data via GSM..."));
  
  // Initialize GPRS connection
  if (initializeGPRSConnection()) {
    // Create minimal JSON payload for GSM transmission
    DynamicJsonDocument doc(256);
    
    doc[F("id")] = config.deviceId;
    doc[F("ts")] = locationData.timestamp;
    doc[F("bat")] = systemStatus.batteryLevel;
    
    if (locationData.valid) {
      doc[F("lat")] = locationData.latitude;
      doc[F("lon")] = locationData.longitude;
    }
    
    if (systemStatus.emergencyMode) {
      doc[F("emg")] = 1;
    }
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    // Send data via HTTP POST over GPRS
    sendHTTPPostViaGSM(jsonString);
  }
}

bool initializeGPRSConnection() {
  Serial.println(F("Initializing GPRS connection..."));
  
  // Attach to GPRS
  if (!sendGSMCommand("AT+CGATT=1", "OK", 10000)) {
    return false;
  }
  
  // Set APN
  String apnCmd = "AT+CSTT=\"" + config.gsmAPN + "\",\"" + config.gsmUser + "\",\"" + config.gsmPassword + "\"";
  if (!sendGSMCommand(apnCmd, "OK", 5000)) {
    return false;
  }
  
  // Bring up wireless connection
  if (!sendGSMCommand("AT+CIICR", "OK", 30000)) {
    return false;
  }
  
  // Get local IP address
  if (!sendGSMCommand("AT+CIFSR", ".", 5000)) {
    return false;
  }
  
  Serial.println(F("GPRS connection established"));
  return true;
}

void sendHTTPPostViaGSM(String jsonData) {
  // Start TCP connection
  String server = config.serverURL;
  server.replace("http://", "");
  int portIndex = server.indexOf(":");
  String host = server.substring(0, portIndex);
  String port = server.substring(portIndex + 1);
  
  String connectCmd = "AT+CIPSTART=\"TCP\",\"" + host + "\"," + port;
  if (!sendGSMCommand(connectCmd, "CONNECT OK", 15000)) {
    return;
  }
  
  // Prepare HTTP request
  String httpRequest = "POST /api/data/sensor HTTP/1.1\r\n";
  httpRequest += "Host: " + host + "\r\n";
  httpRequest += "Content-Type: application/json\r\n";
  httpRequest += "X-API-Key: " + config.apiKey + "\r\n";
  httpRequest += "X-Device-ID: " + config.deviceId + "\r\n";
  httpRequest += "Content-Length: " + String(jsonData.length()) + "\r\n\r\n";
  httpRequest += jsonData;
  
  // Send data length
  String sendCmd = "AT+CIPSEND=" + String(httpRequest.length());
  if (sendGSMCommand(sendCmd, ">", 5000)) {
    // Send HTTP request
    gsmSerial.print(httpRequest);
    
    if (waitForGSMResponse("SEND OK", 10000)) {
      Serial.println(F("Data sent via GSM successfully"));
    }
  }
  
  // Close connection
  sendGSMCommand("AT+CIPCLOSE", "OK", 5000);
}

void ICACHE_FLASH_ATTR sendEmergencyAlert(String message) {
  Serial.println(F("Sending emergency alert to server..."));
  
  DynamicJsonDocument doc(256);
  doc[F("deviceId")] = config.deviceId;
  doc[F("type")] = F("emergency_alert");
  doc[F("message")] = message;
  doc[F("timestamp")] = timeClient.getEpochTime();
  doc[F("priority")] = F("critical");
  
  if (locationData.valid) {
    JsonObject location = doc.createNestedObject(F("location"));
    location[F("latitude")] = locationData.latitude;
    location[F("longitude")] = locationData.longitude;
  }
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  // Send via available connection
  if (systemStatus.wifiConnected) {
    http.begin(config.serverURL + F("/api/alerts"));
    http.addHeader(F("Content-Type"), F("application/json"));
    http.addHeader(F("X-API-Key"), config.apiKey);
    http.addHeader(F("X-Device-ID"), config.deviceId);
    
    int httpResponseCode = http.POST(jsonString);
    Serial.print(F("Emergency alert response: "));
    Serial.println(httpResponseCode);
    http.end();
  }
}

void testServerConnection() {
  Serial.println(F("Testing server connection..."));
  
  http.begin(config.serverURL + "/api/health");
  http.addHeader("X-API-Key", config.apiKey);
  
  int httpResponseCode = http.GET();
  
  if (httpResponseCode == 200) {
    Serial.println(F("Server connection test successful"));
    systemStatus.serverReachable = true;
  } else {
    Serial.println("Server connection test failed: " + String(httpResponseCode));
    systemStatus.serverReachable = false;
  }
  
  http.end();
}

void createDailyLogFile() {
  if (!systemStatus.sdCardMounted) return;
  
  // Get current date
  timeClient.update();
  time_t epochTime = timeClient.getEpochTime();
  struct tm *ptm = gmtime((time_t *)&epochTime);
  
  char dateStr[20];
  sprintf(dateStr, "%04d-%02d-%02d", ptm->tm_year + 1900, ptm->tm_mon + 1, ptm->tm_mday);
  currentDate = String(dateStr);
  
  String fileName = "/data/log_" + currentDate + ".csv";
  
  // Check if file exists, if not create with headers
  if (!SD.exists(fileName)) {
    dataLogFile = SD.open(fileName, FILE_WRITE);
    if (dataLogFile) {
      dataLogFile.println("timestamp,device_id,latitude,longitude,altitude,speed,satellites,battery_level,wifi_rssi,gsm_signal,emergency_mode");
      dataLogFile.close();
      Serial.println("Created log file: " + fileName);
    }
  }
}

void logDataToSDCard() {
  if (!systemStatus.sdCardMounted) return;
  
  // Check if we need to create a new daily file
  timeClient.update();
  time_t epochTime = timeClient.getEpochTime();
  struct tm *ptm = gmtime((time_t *)&epochTime);
  
  char dateStr[20];
  sprintf(dateStr, "%04d-%02d-%02d", ptm->tm_year + 1900, ptm->tm_mon + 1, ptm->tm_mday);
  String newDate = String(dateStr);
  
  if (newDate != currentDate) {
    createDailyLogFile();
  }
  
  String fileName = "/data/log_" + currentDate + ".csv";
  dataLogFile = SD.open(fileName, FILE_APPEND);
  
  if (dataLogFile) {
    String logEntry = String(locationData.timestamp) + ",";
    logEntry += config.deviceId + ",";
    logEntry += String(locationData.latitude, 6) + ",";
    logEntry += String(locationData.longitude, 6) + ",";
    logEntry += String(locationData.altitude, 2) + ",";
    logEntry += String(locationData.speed, 2) + ",";
    logEntry += String(locationData.satellites) + ",";
    logEntry += String(systemStatus.batteryLevel) + ",";
    logEntry += String(systemStatus.wifiRSSI) + ",";
    logEntry += String(systemStatus.gsmSignalStrength) + ",";
    logEntry += String(systemStatus.emergencyMode ? "1" : "0");
    
    dataLogFile.println(logEntry);
    dataLogFile.close();
  }
}

void logEmergencyToSDCard(String message) {
  if (!systemStatus.sdCardMounted) return;
  
  String fileName = "/data/emergency_log.txt";
  File emergencyFile = SD.open(fileName, FILE_APPEND);
  
  if (emergencyFile) {
    emergencyFile.print(timeClient.getFormattedTime());
    emergencyFile.print(" - ");
    emergencyFile.println(message);
    emergencyFile.close();
    
    Serial.println("Emergency logged to SD card");
  }
}

void handleBluetoothCommands() {
  if (!config.bluetoothEnabled || !SerialBT.available()) return;
  
  String command = SerialBT.readString();
  command.trim();
  
  Serial.println("Bluetooth command: " + command);
  
  if (command == "STATUS") {
    sendBluetoothStatus();
  } else if (command == "LOCATION") {
    sendBluetoothLocation();
  } else if (command == "EMERGENCY") {
    triggerEmergencyMode();
    SerialBT.println("Emergency mode activated!");
  } else if (command == "RESET_EMERGENCY") {
    systemStatus.emergencyMode = false;
    SerialBT.println("Emergency mode deactivated");
  } else if (command == "RESTART") {
    SerialBT.println("Restarting device...");
    delay(1000);
    ESP.restart();
  } else {
    SerialBT.println("Unknown command. Available: STATUS, LOCATION, EMERGENCY, RESET_EMERGENCY, RESTART");
  }
}

void ICACHE_FLASH_ATTR sendBluetoothStatus() {
  DynamicJsonDocument doc(256);
  
  doc[F("id")] = config.deviceId;
  doc[F("up")] = systemStatus.uptime / 1000;
  doc[F("bat")] = systemStatus.batteryLevel;
  doc[F("wifi")] = systemStatus.wifiConnected;
  doc[F("gsm")] = systemStatus.gsmConnected;
  doc[F("gps")] = systemStatus.gpsConnected;
  doc[F("emg")] = systemStatus.emergencyMode;
  doc[F("mem")] = systemStatus.freeHeap;
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  SerialBT.println(jsonString);
}

void sendBluetoothLocation() {
  if (locationData.valid) {
    String locationStr = "Lat: " + String(locationData.latitude, 6) + 
                        ", Lon: " + String(locationData.longitude, 6) + 
                        ", Alt: " + String(locationData.altitude) + "m" +
                        ", Sat: " + String(locationData.satellites);
    SerialBT.println(locationStr);
  } else {
    SerialBT.println("GPS location not available");
  }
}

void enterLightSleep(unsigned long duration) {
  // Configure wake up sources
  esp_sleep_enable_timer_wakeup(duration * 1000); // Convert to microseconds
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0); // Wake up on emergency button
  
  // Enter light sleep
  esp_light_sleep_start();
}

void printSystemStatus() {
  Serial.println(F("=== System Status ==="));
  Serial.println("Device ID: " + config.deviceId);
  Serial.println("Uptime: " + String(systemStatus.uptime / 1000) + " seconds");
  Serial.println("Free Heap: " + String(systemStatus.freeHeap) + " bytes");
  Serial.println("Battery: " + String(systemStatus.batteryLevel) + "% (" + String(systemStatus.batteryVoltage) + "V)");
  Serial.println("WiFi: " + String(systemStatus.wifiConnected ? "Connected" : "Disconnected") + 
                 " RSSI: " + String(systemStatus.wifiRSSI) + " dBm");
  Serial.println("GSM: " + String(systemStatus.gsmConnected ? "Connected" : "Disconnected") + 
                 " Signal: " + String(systemStatus.gsmSignalStrength) + "%");
  Serial.println("GPS: " + String(systemStatus.gpsConnected ? "Connected" : "Disconnected"));
  Serial.println("SD Card: " + String(systemStatus.sdCardMounted ? "Mounted" : "Not Mounted"));
  Serial.println("Emergency Mode: " + String(systemStatus.emergencyMode ? "ACTIVE" : "Inactive"));
  
  if (locationData.valid) {
    Serial.println("Location: " + String(locationData.latitude, 6) + ", " + String(locationData.longitude, 6));
    Serial.println("Satellites: " + String(locationData.satellites) + ", HDOP: " + String(locationData.hdop));
  } else {
    Serial.println("Location: Not Available");
  }
  Serial.println(F("===================="));
}
