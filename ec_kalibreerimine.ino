#include <EEPROM.h>
#include <math.h>

// ---------- SEADISTUS ----------
#define EC_PIN A2
#define VREF 5.0
#define ADC_MAX 1023.0

// EEPROM aadressid
const int ADDR_EC_SLOPE = 20;
const int ADDR_EC_INTERCEPT = 24;

// Kalibreerimispunktid
float ecPointLow = NAN;    // 1.413 mS/cm punkt
float ecPointHigh = NAN;   // 12.88 mS/cm punkt

// Lõppvalem:
// EC_final = ecSlope * EC_raw + ecIntercept
float ecSlope = 1.0;
float ecIntercept = 0.0;

// ---------- FUNKTSIOONID ----------

// loeb keskmise pinge
float readAverageVoltage(int samples = 20) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(EC_PIN);
    delay(20);
  }
  float rawAvg = sum / (float)samples;
  return rawAvg * (VREF / ADC_MAX);
}

// DFRobot tüüpiline EC valem
float voltageToRawEC(float voltage) {
  return (133.42 * voltage * voltage * voltage
        - 255.86 * voltage * voltage
        + 857.39 * voltage) * 0.5;
}

// salvestab EEPROM-i
void saveCalibration(float slope, float intercept) {
  EEPROM.put(ADDR_EC_SLOPE, slope);
  EEPROM.put(ADDR_EC_INTERCEPT, intercept);
}

// loeb EEPROM-ist
bool loadCalibration(float &slope, float &intercept) {
  EEPROM.get(ADDR_EC_SLOPE, slope);
  EEPROM.get(ADDR_EC_INTERCEPT, intercept);

  if (isnan(slope) || isnan(intercept)) return false;
  if (slope < -100.0 || slope > 100.0) return false;
  if (intercept < -100.0 || intercept > 100.0) return false;

  return true;
}

// arvutab 2-punkti kalibreerimise
void calculateCalibration() {
  // punktid:
  // (ecPointLow, 1.413)
  // (ecPointHigh, 12.88)
  ecSlope = (12.88 - 1.413) / (ecPointHigh - ecPointLow);
  ecIntercept = 1.413 - ecSlope * ecPointLow;
}

float applyCalibration(float rawEC) {
  return ecSlope * rawEC + ecIntercept;
}

void printHelp() {
  Serial.println();
  Serial.println("=== EC SENSOR CALIBRATION ===");
  Serial.println("Commands:");
  Serial.println("  1  -> salvesta hetke väärtus kui 1413 uS/cm (1.413 mS/cm)");
  Serial.println("  2  -> salvesta hetke väärtus kui 12.88 mS/cm");
  Serial.println("  s  -> salvesta EEPROM-i");
  Serial.println("  l  -> lae EEPROM-ist");
  Serial.println("  c  -> kuva kalibreerimisandmed");
  Serial.println("  x  -> nulli RAM-is olevad punktid");
  Serial.println();
  Serial.println("Juhis:");
  Serial.println("1) Pane andur 1413 uS/cm lahusesse");
  Serial.println("2) Oota kuni näit stabiliseerub");
  Serial.println("3) Saada Serial Monitorist: 1");
  Serial.println("4) Loputa andur");
  Serial.println("5) Pane andur 12.88 mS/cm lahusesse");
  Serial.println("6) Oota kuni näit stabiliseerub");
  Serial.println("7) Saada: 2");
  Serial.println("8) Saada: s");
  Serial.println();
}

void printCalibration() {
  Serial.println("---- EC Calibration data ----");

  Serial.print("Low point raw EC (1.413 mS/cm): ");
  if (isnan(ecPointLow)) Serial.println("not set");
  else Serial.println(ecPointLow, 4);

  Serial.print("High point raw EC (12.88 mS/cm): ");
  if (isnan(ecPointHigh)) Serial.println("not set");
  else Serial.println(ecPointHigh, 4);

  Serial.print("Slope: ");
  Serial.println(ecSlope, 6);

  Serial.print("Intercept: ");
  Serial.println(ecIntercept, 6);

  Serial.println("-----------------------------");
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }

  analogReadResolution(10);

  Serial.println("Starting EC calibration tool...");

  if (loadCalibration(ecSlope, ecIntercept)) {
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
  float rawEC = voltageToRawEC(voltage);
  float calibratedEC = applyCalibration(rawEC);

  Serial.print("Voltage: ");
  Serial.print(voltage, 4);
  Serial.print(" V | Raw EC: ");
  Serial.print(rawEC, 3);
  Serial.print(" mS/cm | Cal EC: ");
  Serial.print(calibratedEC, 3);
  Serial.println(" mS/cm");

  if (Serial.available()) {
    char cmd = Serial.read();

    if (cmd == '1') {
      ecPointLow = voltageToRawEC(readAverageVoltage(30));
      Serial.print("Saved low point (1.413 mS/cm): ");
      Serial.println(ecPointLow, 4);

      if (!isnan(ecPointHigh) && fabs(ecPointHigh - ecPointLow) > 0.001) {
        calculateCalibration();
        Serial.println("Calibration recalculated.");
        printCalibration();
      }
    }
    else if (cmd == '2') {
      ecPointHigh = voltageToRawEC(readAverageVoltage(30));
      Serial.print("Saved high point (12.88 mS/cm): ");
      Serial.println(ecPointHigh, 4);

      if (!isnan(ecPointLow) && fabs(ecPointHigh - ecPointLow) > 0.001) {
        calculateCalibration();
        Serial.println("Calibration recalculated.");
        printCalibration();
      }
    }
    else if (cmd == 's') {
      if (!isnan(ecPointLow) && !isnan(ecPointHigh) && fabs(ecPointHigh - ecPointLow) > 0.001) {
        calculateCalibration();
        saveCalibration(ecSlope, ecIntercept);
        Serial.println("Calibration saved to EEPROM.");
      } else {
        Serial.println("Cannot save: both calibration points must be set first.");
      }
    }
    else if (cmd == 'l') {
      if (loadCalibration(ecSlope, ecIntercept)) {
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
      ecPointLow = NAN;
      ecPointHigh = NAN;
      Serial.println("Calibration points cleared from RAM.");
    }
  }

  delay(1500);
}