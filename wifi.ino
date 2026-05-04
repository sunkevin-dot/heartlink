#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <math.h>
#include "DFRobot_BloodOxygen_S.h"

// =====================
// WIFI / BACKEND
// =====================
const char* WIFI_SSID = "KS";
const char* WIFI_PASSWORD = "applebycanada";

const char* INGEST_URL = "https://ftckqaolfexahqyjgiyf.supabase.co/functions/v1/ingest-vitals";
const char* INGEST_SECRET = "heartlinkcomm123";
const char* PATIENT_ID = "sunkevin01";

// =====================
// START BUTTON
// =====================
#define START_BUTTON_PIN 13

// =====================
// BP CUFF SETTINGS
// =====================
#define BP_START_PIN 9
#define VALVE_PIN 11

#define BP_I2C_SLAVE_ADDR 0x50
#define BP_EEPROM_SIZE 512

// Pattern observed in your BP dump
#define BP_MARKER 48

// =====================
// HR / SpO2 SENSOR SETTINGS
// =====================
#define HR_SDA A3
#define HR_SCL A4
#define HR_I2C_ADDR 0x57

TwoWire HRWire = TwoWire(1);
DFRobot_BloodOxygen_S_I2C MAX30102(&HRWire, HR_I2C_ADDR);

// =====================
// HR 5-ZONE CALIBRATION
// =====================
float correctedHR(float hrRaw) {
  if (hrRaw < 75.0) {
    return 0.70f * hrRaw;
  } else if (hrRaw >= 75.0 && hrRaw <= 90.0) {
    return hrRaw;
  } else if (hrRaw > 90.0 && hrRaw <= 110.0) {
    return (0.40f * hrRaw) + 54.0f;
  } else if (hrRaw > 110.0 && hrRaw <= 125.0) {
    return (0.10f * hrRaw) + 87.0f;
  } else {
    return (0.60f * hrRaw) + 24.5f;
  }
}

// =====================
// HR AVERAGING
// =====================
const int CALIB_COUNT = 7;       // warmup readings to ignore
const int AVG_COUNT = 5;         // readings to average
const unsigned long SENSOR_TIMEOUT_MS = 120000UL;

float spo2Sum = 0.0f;
float hrCorrSum = 0.0f;
int spo2Count = 0;
int hrCount = 0;

float lastHR = NAN;

bool acceptHR(float hr) {
  if (hr < 40 || hr > 180) return false;
  if (!isnan(lastHR) && fabsf(hr - lastHR) > 30.0f) return false;
  lastHR = hr;
  return true;
}

// =====================
// BP RECEIVE BUFFER
// =====================
volatile uint16_t count = 0;
volatile uint8_t eepromData[BP_EEPROM_SIZE];

void receiveEvent(int iData) {
  while (iData-- > 0) {
    uint8_t b = Wire.read();
    if (count < BP_EEPROM_SIZE) {
      eepromData[count] = b;
    }
    count++;
  }
}

// =====================
// WIFI / BACKEND
// =====================
void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected!");
  Serial.println(WiFi.localIP());
}

void sendStatus(const String& stage, const String& message) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.begin(client, INGEST_URL);

  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-ingest-secret", INGEST_SECRET);

  String payload = "{";
  payload += "\"patient_id\":\"" + String(PATIENT_ID) + "\",";
  payload += "\"type\":\"status\",";
  payload += "\"stage\":\"" + stage + "\",";
  payload += "\"message\":\"" + message + "\"";
  payload += "}";

  Serial.println("Sending status...");
  Serial.println(payload);

  int code = http.POST(payload);

  Serial.print("Status HTTP code: ");
  Serial.println(code);

  Serial.println(http.getString());
  http.end();
}

void uploadVitals(float spo2, float hr, int bpSys, int bpDia) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.begin(client, INGEST_URL);

  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-ingest-secret", INGEST_SECRET);

  String payload = "{";
  payload += "\"patient_id\":\"" + String(PATIENT_ID) + "\",";
  payload += "\"heart_rate\":" + String(hr, 2) + ",";
  payload += "\"spo2\":" + String(spo2, 2) + ",";
  payload += "\"systolic_bp\":" + String(bpSys) + ",";
  payload += "\"diastolic_bp\":" + String(bpDia);
  payload += "}";

  Serial.println("Uploading...");
  Serial.println(payload);

  int code = http.POST(payload);

  Serial.print("Upload HTTP code: ");
  Serial.println(code);

  Serial.println(http.getString());
  http.end();
}

// =====================
// HR SENSOR
// =====================
void setupHRSensor() {
  HRWire.begin(HR_SDA, HR_SCL);

  while (!MAX30102.begin()) {
    Serial.println("Sensor fail...");
    delay(1000);
  }

  MAX30102.sensorStartCollect();
  Serial.println("MAX30102 ready.");
}

bool measureHR(float &spo2, float &hr) {
  spo2Sum = 0.0f;
  hrCorrSum = 0.0f;
  spo2Count = 0;
  hrCount = 0;
  lastHR = NAN;

  int warmupCount = 0;
  unsigned long start = millis();

  Serial.println("HR measuring");
  sendStatus("hr_measuring", "HR measuring");

  while ((spo2Count < AVG_COUNT || hrCount < AVG_COUNT) &&
         (millis() - start < SENSOR_TIMEOUT_MS)) {

    MAX30102.getHeartbeatSPO2();

    float s = MAX30102._sHeartbeatSPO2.SPO2;
    float h = MAX30102._sHeartbeatSPO2.Heartbeat;

    if (h > 0 && s > 0) {
      if (warmupCount < CALIB_COUNT) {
        warmupCount++;
        Serial.print("[WARMUP ");
        Serial.print(warmupCount);
        Serial.print("/");
        Serial.print(CALIB_COUNT);
        Serial.print("] Raw HR: ");
        Serial.println(h, 1);
      } else {
        float hCorr = correctedHR(h);

        Serial.print("[READING ");
        Serial.print(hrCount + 1);
        Serial.print("/");
        Serial.print(AVG_COUNT);
        Serial.print("] Raw HR: ");
        Serial.print(h, 1);
        Serial.print(" | Corrected: ");
        Serial.print(hCorr, 1);
        Serial.print(" | SpO2: ");
        Serial.println(s, 1);

        if (spo2Count < AVG_COUNT) {
          spo2Sum += s;
          spo2Count++;
        }

        if (hrCount < AVG_COUNT && acceptHR(h)) {
          hrCorrSum += hCorr;
          hrCount++;
        }
      }
    }

    delay(4000);
  }

  if (spo2Count == AVG_COUNT && hrCount == AVG_COUNT) {
    spo2 = spo2Sum / AVG_COUNT;
    hr = hrCorrSum / AVG_COUNT;
    return true;
  }

  return false;
}

// =====================
// BP DETECTION
// =====================
bool findBP(const uint8_t *data, uint16_t len, int &sys, int &dia) {
  if (len < 3) {
    return false;
  }

  for (int i = (int)len - 3; i >= 0; i--) {
    if (data[i] == BP_MARKER) {
      int s = data[i + 1];
      int d = data[i + 2];

      if (s > d &&
          s > 80 && s < 220 &&
          d > 40 && d < 140) {
        sys = s;
        dia = d;
        return true;
      }
    }
  }

  return false;
}

// =====================
// BP SEQUENCE
// =====================
bool runBloodPressureSequence(int &sys, int &dia) {
  Serial.println("Start cuff manually");
  sendStatus("start_cuff_manually", "start cuff manually");

  noInterrupts();
  count = 0;
  for (int i = 0; i < BP_EEPROM_SIZE; i++) {
    eepromData[i] = 0;
  }
  interrupts();

  while (digitalRead(VALVE_PIN) == HIGH) {
    delay(20);
  }

  Serial.println("BP On-going...");

  unsigned long startWait = millis();
  while (digitalRead(VALVE_PIN) == LOW) {
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 1000) {
      Serial.println("BP On-going...");
      lastPrint = millis();
    }

    if (millis() - startWait > 180000UL) {
      Serial.println("Timeout waiting for BP cuff to finish.");
      sendStatus("error", "Timeout waiting for BP cuff to finish");
      return false;
    }

    delay(20);
  }

  Serial.println("Measurement finished.");
  delay(2000);

  digitalWrite(BP_START_PIN, HIGH);
  delay(200);
  digitalWrite(BP_START_PIN, LOW);

  delay(700);
  delay(200);

  noInterrupts();
  uint16_t localCount = count;
  if (localCount > BP_EEPROM_SIZE) {
    localCount = BP_EEPROM_SIZE;
  }

  uint8_t localData[BP_EEPROM_SIZE];
  for (uint16_t i = 0; i < localCount; i++) {
    localData[i] = eepromData[i];
  }
  interrupts();

  if (localCount == 0) {
    Serial.println("No BP data.");
    sendStatus("error", "No BP data");
    return false;
  }

  if (!findBP(localData, localCount, sys, dia)) {
    Serial.println("BP not found");
    sendStatus("error", "BP not found");
    return false;
  }

  Serial.print("Blood Pressure: ");
  Serial.print(sys);
  Serial.print("/");
  Serial.println(dia);

  return true;
}

// =====================
// MAIN FLOW
// =====================
void runMeasurementSequence() {
  float spo2;
  float hr;

  if (!measureHR(spo2, hr)) {
    Serial.println("Measurement failed/timed out");
    sendStatus("error", "HR measurement failed");
    return;
  }

  Serial.println("HR done");
  sendStatus("hr_done", "HR done");
  sendStatus("start_cuff_manually", "start cuff manually");

  int sys = 0;
  int dia = 0;

  if (!runBloodPressureSequence(sys, dia)) {
    Serial.println("BP failed");
    return;
  }

  Serial.println("==== FINAL RESULT ====");
  Serial.print("SpO2: ");
  Serial.println(spo2, 2);

  Serial.print("HR: ");
  Serial.println(hr, 2);

  Serial.print("BP: ");
  Serial.print(sys);
  Serial.print("/");
  Serial.println(dia);

  uploadVitals(spo2, hr, sys, dia);
  Serial.println("complete");
  sendStatus("complete", "complete");
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(START_BUTTON_PIN, INPUT_PULLUP);

  pinMode(BP_START_PIN, OUTPUT);
  digitalWrite(BP_START_PIN, LOW);

  pinMode(VALVE_PIN, INPUT);

  Wire.begin(BP_I2C_SLAVE_ADDR);
  Wire.onReceive(receiveEvent);

  connectWiFi();
  setupHRSensor();

  Serial.println("Device connected");
  sendStatus("device_connected", "device connected");
  Serial.println("Press the physical button to start measurement.");
}

void loop() {
  static bool lastButtonState = HIGH;
  bool currentButtonState = digitalRead(START_BUTTON_PIN);

  if (lastButtonState == HIGH && currentButtonState == LOW) {
    delay(50);
    if (digitalRead(START_BUTTON_PIN) == LOW) {
      runMeasurementSequence();

      while (digitalRead(START_BUTTON_PIN) == LOW) {
        delay(10);
      }
    }
  }

  lastButtonState = currentButtonState;
  delay(20);
}