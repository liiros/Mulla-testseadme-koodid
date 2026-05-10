#include <EEPROM.h>
#include <math.h>

// ---------- SEADISTUS ----------
#define PH_PIN A1
#define VREF 5.0
#define ADC_MAX 1023.0

// EEPROM aadressid
const int ADDR_SLOPE = 0;
const int ADDR_INTERCEPT = 4;

// Kalibreerimispunktid
float voltage_pH7 = NAN;
float voltage_pH4 = NAN;

// Valem: pH = slope * voltage + intercept
float slope = -5.7;     // algne umbkaudne väärtus
float intercept = 21.34;

// ---------- FUNKTSIOONID ----------
float readAverageVoltage(int samples = 20) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(PH_PIN);
    delay(20);
  }
  float rawAvg = sum / (float)samples;
  return rawAvg * (VREF / ADC_MAX);
}

void saveCalibration(float s, float i) {
  EEPROM.put(ADDR_SLOPE, s);
  EEPROM.put(ADDR_INTERCEPT, i);
}

bool loadCalibration(float &s, float &i) {
  EEPROM.get(ADDR_SLOPE, s);
  EEPROM.get(ADDR_INTERCEPT, i);

  if (isnan(s) || isnan(i)) return false;
  if (s < -20.0 || s > 20.0) return false;
  if (i < -20.0 || i > 40.0) return false;
  return true;
}

void calculateCalibration() {
  // kaks punkti:
  // (voltage_pH7, 7.0)
  // (voltage_pH4, 4.0)
  slope = (4.0 - 7.0) / (voltage_pH4 - voltage_pH7);
  intercept = 7.0 - slope * voltage_pH7;
}

float voltageToPH(float voltage) {
  return slope * voltage + intercept;
}

void printHelp() {
  Serial.println();
  Serial.println("=== pH SENSOR CALIBRATION ===");
  Serial.println("Commands:");
  Serial.println("  7  -> salvesta hetke pinge kui pH 7");
  Serial.println("  4  -> salvesta hetke pinge kui pH 4");
  Serial.println("  s  -> salvesta EEPROM-i");
  Serial.println("  l  -> lae EEPROM-ist");
  Serial.println("  c  -> kuva kalibreerimisandmed");
  Serial.println("  x  -> nulli RAM-is olevad punktid");
  Serial.println();
  Serial.println("Juhis:");
  Serial.println("1) Pane andur pH 7 lahusesse");
  Serial.println("2) Oota kuni pinge stabiliseerub");
  Serial.println("3) Saada Serial Monitorist: 7");
  Serial.println("4) Loputa andur");
  Serial.println("5) Pane andur pH 4 lahusesse");
  Serial.println("6) Oota kuni pinge stabiliseerub");
  Serial.println("7) Saada Serial Monitorist: 4");
  Serial.println("8) Saada: s");
  Serial.println();
}

void printCalibration() {
  Serial.println("---- Calibration data ----");
  Serial.print("pH7 voltage: ");
  if (isnan(voltage_pH7)) Serial.println("not set");
  else Serial.println(voltage_pH7, 4);

  Serial.print("pH4 voltage: ");
  if (isnan(voltage_pH4)) Serial.println("not set");
  else Serial.println(voltage_pH4, 4);

  Serial.print("Slope: ");
  Serial.println(slope, 6);

  Serial.print("Intercept: ");
  Serial.println(intercept, 6);
  Serial.println("--------------------------");
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }

  analogReadResolution(10);

  Serial.println("Starting pH calibration tool...");

  if (loadCalibration(slope, intercept)) {
    Serial.println("Calibration loaded from EEPROM.");
  } else {
    Serial.println("No valid EEPROM calibration found. Using default values.");
  }

  printHelp();
  printCalibration();
}

// ---------- LOOP ----------
void loop() {
  float voltage = readAverageVoltage();
  float phValue = voltageToPH(voltage);

  Serial.print("Voltage: ");
  Serial.print(voltage, 4);
  Serial.print(" V | Estimated pH: ");
  Serial.println(phValue, 2);

  if (Serial.available()) {
    char cmd = Serial.read();

    if (cmd == '7') {
      voltage_pH7 = readAverageVoltage(30);
      Serial.print("Saved pH 7 voltage: ");
      Serial.println(voltage_pH7, 4);

      if (!isnan(voltage_pH4)) {
        calculateCalibration();
        Serial.println("Calibration recalculated.");
        printCalibration();
      }
    }
    else if (cmd == '4') {
      voltage_pH4 = readAverageVoltage(30);
      Serial.print("Saved pH 4 voltage: ");
      Serial.println(voltage_pH4, 4);

      if (!isnan(voltage_pH7)) {
        calculateCalibration();
        Serial.println("Calibration recalculated.");
        printCalibration();
      }
    }
    else if (cmd == 's') {
      if (!isnan(voltage_pH7) && !isnan(voltage_pH4)) {
        saveCalibration(slope, intercept);
        Serial.println("Calibration saved to EEPROM.");
      } else {
        Serial.println("Cannot save: both pH 7 and pH 4 points must be set first.");
      }
    }
    else if (cmd == 'l') {
      if (loadCalibration(slope, intercept)) {
        Serial.println("Calibration loaded from EEPROM.");
        printCalibration();
      } else {
        Serial.println("No valid calibration found in EEPROM.");
      }
    }
    else if (cmd == 'c') {
      printCalibration();
    }
    else if (cmd == 'x') {
      voltage_pH7 = NAN;
      voltage_pH4 = NAN;
      Serial.println("Calibration points cleared from RAM.");
    }
  }

  delay(1500);
}