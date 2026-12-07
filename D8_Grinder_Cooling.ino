// D8 grinder cooling model - Arduino UNO Q (arduino:zephyr:unoq)
// Prints predicted cycles for two iterations to Serial at 115200.

#include "CoolingModel.h"
#include "Report.h"
#include "TestCases.h"

// Set to 1 if an LM35 is wired to A0.
#define USE_TEMP_SENSOR 0

const int TEMP_SENSOR_PIN = A0;
const float ADC_REFERENCE_VOLTS = 5.0f;
const float ADC_MAX_COUNTS = 1023.0f;
const float LM35_VOLTS_PER_C = 0.010f;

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
  return volts / LM35_VOLTS_PER_C - ambientC;
#else
  (void)ambientC;
  return 0.0f;
#endif
}

void runModel() {
  const GrinderConfig& baseline = TestCases::baseline();
  int passed = 0;
  int total = 0;

  printHeader(serialSink, baseline);

  for (int iter = 0; iter < TestCases::kIterationCount; ++iter) {
    const TestCases::TestIteration& iteration = TestCases::kIterations[iter];
    int iterationPassed = 0;

    printIterationTitle(serialSink, iter + 1);

    for (int i = 0; i < iteration.caseCount; ++i) {
      const GrinderConfig& config = iteration.cases[i];
      CoolingPrediction prediction = predictCooling(config, baseline);

      printCase(serialSink, i + 1, config, prediction);

#if USE_TEMP_SENSOR
      Serial.print("  Measured rise    : ");
      Serial.print(readSensorRiseK(22.0f), 1);
      Serial.println(" K");
#endif

      ++total;
      if (prediction.meetsTarget) {
        ++passed;
        ++iterationPassed;
      }
    }

    printIterationSummary(serialSink, iter + 1, iteration.caseCount,
                          iterationPassed);
  }

  printSummary(serialSink, total, passed);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  runModel();
  Serial.println();
  Serial.println("Model run complete. Reset the board to run again.");
}

void loop() {
  delay(1000);
}
