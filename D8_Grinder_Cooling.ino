/*
 * D8 Grinder Cooling Model
 * Team J - coffee grinder shell with ventilation openings + cooling fan
 *
 * Board: Arduino UNO Q (arduino:zephyr:unoq)
 *
 * What it does
 * ------------
 * Takes CAD measurements (enclosure volume, vent area) plus the fan's airflow
 * rating and predicts how many consecutive grinding cycles the redesigned
 * grinder can finish before the motor overheats and shuts down. The stock
 * shell is the calibrated baseline (5 cycles measured). Three cases are run,
 * matching the Iteration 1 test plan, and results print to the Serial Monitor.
 *
 * This sketch needs no sensors. If a temperature sensor is wired later, set
 * USE_TEMP_SENSOR to 1 to also print measured shell temperature rise.
 *
 * Library dependencies: none.
 */

#include "CoolingModel.h"
#include "Report.h"
#include "TestCases.h"

// ---------------------------------------------------------------------------
// Optional temperature sensor (LM35-style analog output). Leave at 0 for the
// modeled version required by the plan.
// ---------------------------------------------------------------------------
#define USE_TEMP_SENSOR 0

const int TEMP_SENSOR_PIN = A0;
const float ADC_REFERENCE_VOLTS = 5.0f;
const float ADC_MAX_COUNTS = 1023.0f;
const float LM35_VOLTS_PER_C = 0.010f;  // 10 mV per degree C

class SerialSink : public TextSink {
 public:
  void println(const char* line) override {
    Serial.println(line);
  }
  void println() override {
    Serial.println();
  }
};

SerialSink serialSink;

float readSensorRiseK(float ambientC) {
#if USE_TEMP_SENSOR
  int counts = analogRead(TEMP_SENSOR_PIN);
  float volts = (static_cast<float>(counts) / ADC_MAX_COUNTS) * ADC_REFERENCE_VOLTS;
  float celsius = volts / LM35_VOLTS_PER_C;
  return celsius - ambientC;
#else
  (void)ambientC;
  return 0.0f;
#endif
}

void runModel() {
  const GrinderConfig& baseline = TestCases::baseline();
  int passed = 0;

  printHeader(serialSink, baseline);

  for (int i = 0; i < TestCases::kCount; ++i) {
    const GrinderConfig& config = TestCases::kCases[i];
    CoolingPrediction prediction = predictCooling(config, baseline);

    printCase(serialSink, i + 1, config, prediction);

#if USE_TEMP_SENSOR
    float rise = readSensorRiseK(22.0f);
    Serial.print("  Measured rise    : ");
    Serial.print(rise, 1);
    Serial.println(" K");
#endif

    if (prediction.meetsTarget) {
      ++passed;
    }
  }

  printSummary(serialSink, TestCases::kCount, passed);
}

void setup() {
  Serial.begin(115200);

  // Give the UNO Q serial port a moment to attach before printing.
  delay(1500);

  runModel();

  Serial.println();
  Serial.println("Model run complete. Reset the board to run again.");
}

void loop() {
  // The model is deterministic; nothing to do continuously.
  delay(1000);
}
