<!-- this is for educational purpose only, just making thsi for YCCE hackthon -->


# Componets We have To Use:
 - 2 ESP32-WROOM-32 (ESP32-1 and ESP32-2, 4MB Flash, 240MHz, 2.4GHz WiFi and Bluetooth each)
 - Waterproof temperature probe sensor DS18B20 (For Body Temperature Monitoring)
 - 1 MAX30110 (Heart Rate and SpO2 Sensor)
 - 1 OLED Display (HW-239A) 
 - Pulse Sensor XD-58C (For Heart Rate Monitoring)
 - NEO-6M-0-001 GPS Module (For Location Tracking)
 - ACCELEROMETER GY-61 (To Detect Fall Down)
 - BUZZER
 - 1 VIBRATOR MOTOR (For Alerting, for emergency alert, Gesutrue Control)
 - SIM800L GSM Module (For SMS Alert, for emergency alert, to send data to server)
 - 1 Power Bank (5V 2A) 
 - BMP180 (BMP180 Barometric Pressure/Temperature/Altitude Sensor)
 - Micro SD Card Module (For Data Logging, offline data storage,optional)
 - Adruino nano (optional, for additional sensors or controls)
 - AD8232 (For ECG Monitoring, for more accuracy, optional)
 -  6x6x5mm Tactile Push Button Switch (to on dispaly for 30 sec, optional)
  



# How It Works 

my laptop(this laptop) will be the server, it will collect data from esp32 and store it in database(mongoDB, Which Is already Installed in this Laptop locally), and also display it on web page, for remote monitoring. esp32 will send data to server using wifi, or The GSM module(SIM800L) will send data to server using HTTP POST request, if wifi is not available. the web page will be created using HTML, CSS, JS, and will be hosted using Node.js and Express.js. the web page will be responsive, so it can be accessed from any device. the web page will display the data in real-time using Socket.io. the web page will also have a login system for security purposes. the web page will also have a dashboard to display the data in a graphical format using Chart.js. the web page will also have an alert system to notify the user in case of emergency. the alert system will send an email and SMS to the user in case of emergency. the user can also set threshold values for each parameter, and if the value exceeds the threshold, an alert will be triggered.


the "ESP32-1" and "ESP32-2", the first esp32 will be used for body temperature monitoring, heart rate monitoring, and fall detection, and the second esp32 will be used for location tracking, ECG monitoring, and data logging. the first esp32 will send data to the server using wifi, and the second esp32 will send data to the server using GSM module. the first esp32 will also have a buzzer and a vibrator motor to alert the user in case of emergency. the second esp32 will have a GPS module to track the location of the user.

each Device(Compelete Wearble band) will have a unique ID, which will be used to identify the device in the database. the device ID will be sent to the server along with the data. the server will store the data in the database and will also send the data to the web page for display. That ID Is Basically the MAC address of the ESP32, which is unique for each device. but We Will Dispaly the ID in a user-friendly format, like "Device-1", "Device-2", Or Personas Name, etc.

When Device is Powered On, Then It Will Host it's Own wifi (in that a webpage/webserver) , Which Will Be a protected  Wifi Network (by The Name of "Life Link" and password "Life Link " and Show QR On Oled Display for easier connection), Then connected user will be redirected to the web page, where they can enter their details, like fullname, emegency Phone , Hospital phone number, they have to craete their credentials to login on laptop hosted web server?page ,home Wifi SSID and Password then Device will connect to provieded home Wifi. and then they can start using the device. this user Provied informations should be availbe to see on the laptop hoseted webpage,  .the device will also have a button to turn on the display for 30 seconds, so that the user can see the data on the display. the device will also have a button to turn on/off the buzzer and vibrator motor.

 - Add battery level monitoring and low-battery alerts
 - Implement a mesh network between devices for better coverage
 - Use MQTT protocol for more efficient data transmission
 - Don't Add End-to-End Encryption for any data transmission
 - Add more sensors like GSR, EMG, etc. for more health parameters
 - use standard parameters 
 - Add medication reminders or other health management features
 - Sensor fusion algorithms to improve accuracy (combining data from multiple sensors)
 - Adaptive sampling rates based on activity/need
 - Filter algorithms for noise reduction in sensor readings
 - Create a notification system for sensor failures
 - Consider using a lightweight MQTT broker for more efficient communication
 - Predictive analytics: Detect deteriorating conditions before they become critical
 - Sleep analysis: Track sleep quality using the existing sensors
 - False positives: Balance sensitivity for alerts to avoid alarm fatigue
 - Database optimization: MongoDB sharding for larger deployments
 - Caching layer: Add Redis for frequently accessed data
 - fall prevention: Not just detection - analyze gait and warn about increased fall risk

<!-- Also We Can Train Ai Over This data to pridict in eailry Stages -->

