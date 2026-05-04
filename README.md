# ESP32 Health Monitoring System

## Description
This project uses an ESP32-S3 Feather to measure heart rate, SpO2, and blood pressure using a MAX30102 sensor and an I2C blood pressure cuff.


## Hardware Connections
Component PINS → ESP32 PINS
- MAX30102:
  - SDA → A3
  - SCL → A4
  - 3V3 → 3V
  - GND → GND

- BP Cuff:
  - SDA → SDA
  - SCL → SCL
  - START_VCC/START_GND → 9 (via transistor circuit)
  - VALVE → 11
  - VCC → 3V
  - GND → GND

- Button → 13 and GND

## Notes
- WiFi/hotspot must be ON before powering device
- BP cuff must be started manually when prompted

## Dependencies (Libraries to download in Arduino IDE)
- DFRobot_BloodOxygen_S
- WiFi (ESP32)
- HTTPClient
- WiFiClientSecure

## HOW TO RUN
## 1. Install Arduino IDE

1. Go to:
   https://www.arduino.cc/en/software

2. Download Arduino IDE for your operating system (Windows, macOS, or Linux)

3. Install the software:
   - macOS: Drag Arduino into Applications
   - Windows: Run installer
   - Linux: Extract and run

4. Open Arduino IDE after installation

---

## 2. Install ESP32 Board Package

1. Open Arduino IDE

2. Go to: Arduino IDE → Preferences

3. In "Additional Board Manager URLs", paste: https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

4. Click **OK**

5. Go to: Tools → Board → Boards Manager

6. In search bar, type: ESP32

7. Install: ESP32 by Espressif Systems


---

## 3. Install Required Libraries

1. Go to: Sketch → Include Library → Manage Libraries

2. Search and install: DFRobot_BloodOxygen_S


3. The following libraries are already included with ESP32:
- WiFi
- HTTPClient
- WiFiClientSecure

---

## 4. Setup WiFi Connection

1. Turn ON your WiFi or mobile hotspot

2. Ensure:
- Network is **2.4 GHz** (ESP32 requirement)
- SSID matches code
- Password matches code

3. In the Arduino code, verify:
const char* WIFI_SSID = "your_network";
const char* WIFI_PASSWORD = "your_password";


---

## 5. Upload Code to ESP32

1. Connect ESP32 to your computer via USB

2. Open the `wifi.ino` file in Arduino IDE

3. Select board: Tools → Board → ESP32S3 Dev Module

4. Select correct port: Tools → Port → (your ESP32 device)

5. Click: Upload

6. Wait for: Done uploading

## 6. Create an Account on HeartLink Website

1. Open the HeartLink website in your browser

2. Click **Sign Up**. Choose sign up as patient/clinician/caregiver.

3. Enter:
- Email
- Password
- Required personal details

4. Verify email if prompted

5. Log in using your credentials

---

## 7. Full Measurement Workflow (Device + HeartLink)

This section describes the complete process from connecting the device to viewing the final results on the HeartLink platform. MEASURING TAB ONLY AVAILABLE FOR PATIENTS. Caregiver and clinician accounts can only view linked patient account data.

---

### 7.1 Power On and Connect the Device

1. Power the ESP32 device using battery or USB  
2. The device will automatically:
   - Boot and initialize sensors  
   - Connect to WiFi  
3. Once connected, the system sends the message: device connected
4. This message should appear in the **Live Messages panel** on HeartLink  

---

### 7.3 Start the Measurement

1. Press the physical button on the PCB right next to the ESP32 feather board
2. The system begins measurement  
3. HeartLink will display: HR measuring
---

### 7.4 Heart Rate and SpO2 Measurement

1. Place your finger on the MAX30102 sensor  
2. Keep your finger still during measurement  
3. The ESP32 collects multiple readings and processes them  
4. When finished, HeartLink displays: HR done
---

### 7.5 Transition to Blood Pressure Measurement

1. Immediately after HR measurement, HeartLink displays: start cuff manually
2. Press the **start button on the blood pressure cuff**

---

### 7.6 Blood Pressure Measurement

1. The cuff will inflate and measure automatically  
2. The ESP32 monitors the cuff using the VALVE signal  
3. After completion:
- ESP32 reads data from the cuff via I2C  
- Extracts systolic and diastolic values  

---

### 7.7 Data Upload

1. The ESP32 combines:
- Heart Rate  
- SpO2  
- Blood Pressure values  
2. The system sends data to the backend using JSON  

---

### 7.8 View Results

1. After upload, HeartLink displays: complete
2. The final values will appear:
- Heart Rate  
- SpO2  
- Systolic BP  
- Diastolic BP  

---

### 7.9 Repeat Measurement

1. To run another measurement:
- Press the physical button on the PCB next to the feather board again  
2. The system will repeat the full process (from HR)  

---

### 7.10 Troubleshooting

#### ESP32 not connecting to WiFi
- Ensure hotspot is ON before powering device
- Use 2.4 GHz network

---

#### HR sensor not working
- Check SDA/SCL wiring
- Ensure finger placement
- Might be due to measurement timeout (place index finger gently on the LED unit of the sensor and run again)

---

#### BP not detected
- Ensure cuff is started manually
- Check START and VALVE pin connections
- Ensure minimal movement when measuring
- Ensure cuff is wore tight enough around wrist and start again

---

## 8. How to View Your Results

This section explains how to access and interpret measurement results on the HeartLink platform after completing a measurement cycle.

---

### 8.1 View Most Recent Measurement

1. The latest measurement results are automatically uploaded and displayed on the **dashboard (landing page)**  

2. The most recent data includes:
- Heart Rate (HR)
- Systolic Blood Pressure (Sys BP)
- Diastolic Blood Pressure (Dia BP)
- SpO2
- Weight (if available)

---

### 8.2 Health Status Indicator

1. A **health status summary** is displayed at the **top of the landing page**  
2. This status is determined by comparing the measured values against predefined threshold ranges  
3. It provides a quick assessment of the user's overall condition  

---

### 8.3 View Trends

1. Scroll down on the landing page  
2. Historical trends for each vital sign are displayed  
3. These graphs allow users to:
- Observe changes over time  
- Identify patterns in physiological data  

---

### 8.4 View Full Measurement History

1. Click on: History (top navigation bar)
2. This page displays all past measurements recorded by the system  
3. Users can review previous results for comparison and tracking  

---

### 8.5 Access Settings

1. Click on: Settings (top navigation bar)
2. This section includes:
- Baseline threshold values used to determine health status  
- User account information  

3. Threshold values can be used to understand how health status is classified  

---

### 8.6 Summary

The HeartLink interface provides:
- Immediate display of the **most recent measurement**
- A **health status indicator** for quick evaluation
- **Trend visualization** for long-term monitoring
- Access to **full measurement history**
- Configurable **baseline thresholds** in settings

These features allow users to monitor both real-time and long-term health data effectively.
