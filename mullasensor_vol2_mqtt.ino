#include <OneWire.h>
#include <DallasTemperature.h>
#include <EEPROM.h>
#include <WiFiS3.h>
#include <ArduinoMqttClient.h>
#include <math.h>

// ---------- WIFI / MQTT ----------
const char WIFI_SSID[] = "Liiros";
const char WIFI_PASS[] = "maasikas";

const char MQTT_BROKER[] = "10.34.247.128";
const int  MQTT_PORT = 1883;

const char MQTT_TOPIC_SENSORS[] = "mullaproov/1/sensors";
const char MQTT_TOPIC_STATUS[]  = "mullaproov/1/status";
const char MQTT_CLIENT_ID[]     = "uno-r4-mullaproov-1";

// ---------- PINID ----------
#define TEMP 2
#define NIISKUS A0
#define PH A1
#define EC A2

// ---------- DS18B20 ----------
OneWire oneWire(TEMP);
DallasTemperature tempSensors(&oneWire);

// ---------- WIFI/MQTT ----------
WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

// ---------- EEPROM AADRESSID ----------
#define ADDR_PH_SLOPE      0
#define ADDR_PH_INTERCEPT  4
#define ADDR_EC_SLOPE      20
#define ADDR_EC_INTERCEPT  24

// ---------- KALIBREERIMISMUUTUJAD ----------
float phSlope = -5.7;
float phIntercept = 21.34;

float ecSlope = 1.0;
float ecIntercept = 0.0;

// ---------- MUUTUJAD ----------
float temperatureC = 25.0;
float phVoltage = 0.0;
float phValue = 7.0;
float ecVoltage = 0.0;
float ecValue = 0.0;

// ---------- NIISKUSE KALIBREERIMINE ----------
int dryValue = 483;
int wetValue = 200;

// ---------- AJASTUS ----------
unsigned long lastPublish = 0;
const unsigned long publishInterval = 5000;

// ---------- pH FUNKTSIOONID ----------
void loadPHCalibration() {
  EEPROM.get(ADDR_PH_SLOPE, phSlope);
  EEPROM.get(ADDR_PH_INTERCEPT, phIntercept);

  if (isnan(phSlope) || isnan(phIntercept)) {
    phSlope = -5.7;
    phIntercept = 21.34;
    Serial.println("No valid pH calibration found.");
  } else {
    Serial.println("pH calibration loaded.");
    Serial.print("pH slope: ");
    Serial.println(phSlope, 6);
    Serial.print("pH intercept: ");
    Serial.println(phIntercept, 6);
  }
}

float calculatePH(float voltage) {
  return phSlope * voltage + phIntercept;
}

// ---------- EC FUNKTSIOONID ----------
float voltageToRawEC(float voltage) {
  return (133.42 * voltage * voltage * voltage
        - 255.86 * voltage * voltage
        + 857.39 * voltage) * 0.5;
}

float calculateEC(float voltage, float temperature) {
  float rawEC = voltageToRawEC(voltage);

  // temperatuurikompensatsioon 25 C peale
  float tempCoef = 1.0 + 0.02 * (temperature - 25.0);
  float compensatedEC = rawEC / tempCoef;

  // kalibreerimine EEPROM-ist
  float finalEC = ecSlope * compensatedEC + ecIntercept;
  return finalEC;
}

void loadECCalibration() {
  EEPROM.get(ADDR_EC_SLOPE, ecSlope);
  EEPROM.get(ADDR_EC_INTERCEPT, ecIntercept);

  if (isnan(ecSlope) || isnan(ecIntercept) || ecSlope == 0) {
    ecSlope = 1.0;
    ecIntercept = 0.0;
    Serial.println("No valid EC calibration found.");
  } else {
    Serial.println("EC calibration loaded.");
    Serial.print("EC slope: ");
    Serial.println(ecSlope, 6);
    Serial.print("EC intercept: ");
    Serial.println(ecIntercept, 6);
  }
}

// ---------- WIFI ----------
void connectWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.disconnect();
  delay(1000);

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int retries = 0;

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);

    retries++;
    if (retries > 20) {
      Serial.println("\nRetrying WiFi...");
      WiFi.disconnect();
      delay(2000);
      WiFi.begin(WIFI_SSID, WIFI_PASS);
      retries = 0;
    }
  }

  Serial.println("\nWiFi connected!");

  while (WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
    Serial.println("Waiting for IP...");
    delay(1000);
  }

  Serial.print("Arduino IP: ");
  Serial.println(WiFi.localIP());
}

// ---------- MQTT ----------
void connectMQTT() {
  mqttClient.setId(MQTT_CLIENT_ID);
  mqttClient.setKeepAliveInterval(30);
  mqttClient.setConnectionTimeout(5000);

  mqttClient.beginWill(MQTT_TOPIC_STATUS, true, 1);
  mqttClient.print("offline");
  mqttClient.endWill();

  Serial.print("Connecting to MQTT broker");
  while (!mqttClient.connect(MQTT_BROKER, MQTT_PORT)) {
    Serial.print(".");
    delay(3000);
  }

  Serial.println();
  Serial.println("MQTT connected");

  mqttClient.beginMessage(MQTT_TOPIC_STATUS, true, 1);
  mqttClient.print("online");
  mqttClient.endMessage();
}

void ensureConnections() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost, reconnecting...");
    connectWiFi();
  }

  if (!mqttClient.connected()) {
    Serial.println("MQTT lost, reconnecting...");
    connectMQTT();
  }
}

void publishSensorData(float temperature, int moistureRaw, int moisturePercent,
                       int phRaw, float phVoltage, float phValue,
                       int ecRaw, float ecVoltage, float ecValue) {
  mqttClient.beginMessage(MQTT_TOPIC_SENSORS);
  mqttClient.print("{");
  mqttClient.print("\"temperature\":");
  mqttClient.print(temperature, 2);
  mqttClient.print(",");

  mqttClient.print("\"moisture_raw\":");
  mqttClient.print(moistureRaw);
  mqttClient.print(",");

  mqttClient.print("\"moisture_percent\":");
  mqttClient.print(moisturePercent);
  mqttClient.print(",");

  mqttClient.print("\"ph_raw\":");
  mqttClient.print(phRaw);
  mqttClient.print(",");

  mqttClient.print("\"ph_voltage\":");
  mqttClient.print(phVoltage, 3);
  mqttClient.print(",");

  mqttClient.print("\"ph\":");
  mqttClient.print(phValue, 2);
  mqttClient.print(",");

  mqttClient.print("\"ec_raw\":");
  mqttClient.print(ecRaw);
  mqttClient.print(",");

  mqttClient.print("\"ec_voltage\":");
  mqttClient.print(ecVoltage, 3);
  mqttClient.print(",");

  mqttClient.print("\"ec_ms_cm\":");
  mqttClient.print(ecValue, 3);
  mqttClient.print("}");

  mqttClient.endMessage();
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }

  analogReadResolution(10);

  tempSensors.begin();
  loadPHCalibration();
  loadECCalibration();

  Serial.println("System started...");
  Serial.println("Sensors: DS18B20 + Moisture + pH + EC + MQTT");
  Serial.println();

  connectWiFi();
  connectMQTT();
}

// ---------- LOOP ----------
void loop() {
  ensureConnections();
  mqttClient.poll();

  tempSensors.requestTemperatures();
  temperatureC = tempSensors.getTempCByIndex(0);
  if (temperatureC == DEVICE_DISCONNECTED_C) {
    temperatureC = 25.0;
  }

  int moistureRaw = analogRead(NIISKUS);
  int moisturePercent = map(moistureRaw, dryValue, wetValue, 0, 100);
  moisturePercent = constrain(moisturePercent, 0, 100);

  int phRaw = analogRead(PH);
  phVoltage = phRaw * (5.0 / 1023.0);
  phValue = calculatePH(phVoltage);

  int ecRaw = analogRead(EC);
  ecVoltage = ecRaw * (5.0 / 1023.0);
  ecValue = calculateEC(ecVoltage, temperatureC);

  Serial.println("----- SENSOR DATA -----");

  Serial.print("Temperatuur: ");
  Serial.print(temperatureC, 2);
  Serial.println(" C");

  Serial.print("Niiskus raw: ");
  Serial.print(moistureRaw);
  Serial.print(" | Niiskus: ");
  Serial.print(moisturePercent);
  Serial.println(" %");

  Serial.print("pH raw: ");
  Serial.print(phRaw);
  Serial.print(" | pH pinge: ");
  Serial.print(phVoltage, 3);
  Serial.print(" V | pH väärtus: ");
  Serial.println(phValue, 2);

  Serial.print("EC raw: ");
  Serial.print(ecRaw);
  Serial.print(" | EC pinge: ");
  Serial.print(ecVoltage, 3);
  Serial.print(" V | EC väärtus: ");
  Serial.print(ecValue, 3);
  Serial.println(" mS/cm");

  Serial.println();

  if (millis() - lastPublish >= publishInterval) {
    lastPublish = millis();
    publishSensorData(
      temperatureC,
      moistureRaw, moisturePercent,
      phRaw, phVoltage, phValue,
      ecRaw, ecVoltage, ecValue
    );
    Serial.println("MQTT publish done.");
  }

  delay(500);
}