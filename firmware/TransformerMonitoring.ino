#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_INA219.h>

Adafruit_INA219 ina219;

// =====================
// WIFI
// =====================
const char* ssid = "Snejuu";
const char* password = "sneju1234";

// Spring Boot API
const char* serverUrl =
  "http://192.168.9.205:8081/api/sensors";

// =====================
// SENSOR PINS
// =====================
const int smokePin = 27;
const int thermistorPin = 35;

// =====================
// THRESHOLDS
// =====================
const int heatThreshold = 3900;

// 10 A = 10000 mA
const float currentThreshold = 10000.0;

// =====================
// SETUP
// =====================
void setup() {

  Serial.begin(115200);

  pinMode(smokePin, INPUT);

  // INA219
  // SDA = GPIO22
  // SCL = GPIO21
  Wire.begin(22, 21);

  if (!ina219.begin()) {
    Serial.println("INA219 NOT FOUND!");
    while (1) {
      delay(100);
    }
  }

  // INA219 calibration
  ina219.setCalibration_32V_2A();

  // =====================
  // WIFI CONNECTION
  // =====================

  Serial.println();
  Serial.println("Connecting to WiFi...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("==============================");
  Serial.println("WIFI CONNECTED");
  Serial.println("==============================");

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());
}

// =====================
// LOOP
// =====================
void loop() {

  // =====================
  // MQ2 SMOKE
  // =====================

  int smokeState = digitalRead(smokePin);

  bool smokeDetected = (smokeState == LOW);

  float smokeValue;

  if (smokeDetected) {
    smokeValue = 200.0;
  } else {
    smokeValue = 50.0;
  }

  // =====================
  // THERMISTOR
  // =====================

  int thermistorValue = analogRead(thermistorPin);

  float temperature =
    map(thermistorValue, 0, 4095, 20, 100);

  bool heatDetected =
    (thermistorValue > heatThreshold);

  // =====================
  // INA219
  // =====================

  float voltage =
    ina219.getBusVoltage_V();

  float current_mA =
    ina219.getCurrent_mA();

  float current_A =
    current_mA / 1000.0;

  float power_mW =
    ina219.getPower_mW();

  bool highCurrent =
    (current_mA > currentThreshold);

  // =====================
  // HAZARD LOGIC
  // =====================

  bool hazardDetected =
    smokeDetected &&
    heatDetected &&
    highCurrent;

  // =====================
  // SERIAL MONITOR
  // =====================

  Serial.println();
  Serial.println("--------------------------------");

  Serial.print("Smoke: ");

  if (smokeDetected) {
    Serial.println("DETECTED");
  } else {
    Serial.println("NO SMOKE");
  }

  Serial.print("Thermistor ADC: ");
  Serial.println(thermistorValue);

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Heat: ");

  if (heatDetected) {
    Serial.println("DETECTED");
  } else {
    Serial.println("NO HEAT");
  }

  Serial.print("Current: ");
  Serial.print(current_A, 3);
  Serial.println(" A");

  Serial.print("Voltage: ");
  Serial.print(voltage, 2);
  Serial.println(" V");

  Serial.print("Power: ");
  Serial.print(power_mW, 2);
  Serial.println(" mW");

  // =====================
  // WARNINGS
  // =====================

  if (smokeDetected) {
    Serial.println("WARNING: SMOKE DETECTED!");
  }

  if (heatDetected) {
    Serial.println("WARNING: HIGH HEAT!");
  }

  if (highCurrent) {
    Serial.println("WARNING: HIGH CURRENT!");
  }

  // =====================
  // HAZARD
  // =====================

  if (hazardDetected) {

    Serial.println();
    Serial.println("🚨 HAZARD DETECTED 🚨");

  } else {

    Serial.println("SYSTEM STATUS: SAFE");
  }

  // =====================
  // SEND DATA TO SPRING BOOT
  // =====================

  if (WiFi.status() == WL_CONNECTED) {

    HTTPClient http;

    http.begin(serverUrl);

    http.addHeader(
      "Content-Type",
      "application/json"
    );

    // JSON DATA
    String json = "{";

    json += "\"temperature\":";
    json += String(temperature, 2);

    json += ",";

    json += "\"smoke\":";
    json += String(smokeValue, 2);

    json += ",";

    json += "\"currentValue\":";
    json += String(current_A, 3);

    json += ",";

    json += "\"vibration\":0";

    json += ",";

    json += "\"heat\":";
    json += heatDetected ? "true" : "false";

    json += ",";

    json += "\"voltage\":";
    json += String(voltage, 2);

    json += ",";

    json += "\"power\":";
    json += String(power_mW, 2);

    json += ",";

    json += "\"hazard\":";
    json += hazardDetected ? "true" : "false";

    json += "}";

    Serial.println();
    Serial.println("Sending JSON:");
    Serial.println(json);

    int responseCode =
      http.POST(json);

    Serial.print("Server Response: ");
    Serial.println(responseCode);

    http.end();

  } else {

    Serial.println("WiFi DISCONNECTED!");
  }

  delay(5000);
}
