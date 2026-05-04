# ESP32 Health Monitoring System

## Description
This project uses an ESP32-S3 Feather to measure heart rate, SpO2, and blood pressure using a MAX30102 sensor and an I2C blood pressure cuff.

## How to Run

1. Install Arduino IDE
2. Install ESP32 board package
3. Install library:
   - DFRobot_BloodOxygen_S
4. Upload code to ESP32
5. Power device
6. Press button to start measurement
7. View results on Lovable dashboard

## Hardware Connections

- MAX30102:
  - SDA → A3
  - SCL → A4

- BP Cuff:
  - SDA/SCL → ESP32 I2C
  - START → GPIO9
  - VALVE → GPIO11

- Button:
  - GPIO13 → GND

## Notes
- WiFi hotspot must be ON before powering device
- BP cuff must be started manually when prompted

## Dependencies (Libraries to download in Arduino IDE)
- DFRobot_BloodOxygen_S
- WiFi (ESP32)
- HTTPClient
- WiFiClientSecure
