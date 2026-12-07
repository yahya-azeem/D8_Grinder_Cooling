// Host-side unit tests for the cooling model.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "CoolingModel.h"
#include "Report.h"
#include "TestCases.h"

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const char* expression, const char* file, int line,
           const char* note = "") {
  ++g_checks;
  if (!condition) {
    ++g_failures;
    std::printf("FAIL %s:%d  %s  %s\n", file, line, expression, note);
  }
}

#define CHECK(expr) check((expr), #expr, __FILE__, __LINE__)
#define CHECK_NEAR(actual, expected, tolerance)                              \
  do {                                                                      \
    const double a_ = static_cast<double>(actual);                          \
    const double e_ = static_cast<double>(expected);                        \
    const double t_ = static_cast<double>(tolerance);                       \
    check(std::fabs(a_ - e_) <= t_, #actual " ~= " #expected, __FILE__,     \
          __LINE__);                                                        \
  } while (0)

class StringSink : public TextSink {
 public:
  void println(const char* line) override {
    text += line;
    text += '\n';
  }
  void println() override { text += '\n'; }
  std::string text;
};

const GrinderConfig& stock() { return TestCases::kIteration1Cases[0]; }
const GrinderConfig& smallVents() { return TestCases::kIteration1Cases[1]; }
const GrinderConfig& prototype() { return TestCases::kIteration1Cases[2]; }

void testStockBaselineReproducesFiveCycles() {
  CoolingPrediction p = predictCooling(stock(), stock());
  CHECK(p.valid);
  CHECK(p.completedCycles == 5);
  CHECK(p.limitReached);
  CHECK(!p.continuous);
  CHECK(!p.meetsTarget);
  CHECK_NEAR(p.coolingFactor, 1.00f, 0.001f);
  CHECK_NEAR(p.airChangesPerMin, 0.00f, 0.01f);
}

void testPrototypeMeetsTargetAtElevenCycles() {
  CoolingPrediction p = predictCooling(prototype(), stock());
  CHECK(p.valid);
  CHECK(p.completedCycles == 11);
  CHECK(p.meetsTarget);
  CHECK(p.limitReached);
  CHECK(p.coolingFactor > 3.0f);
  CHECK(p.tauSeconds < tauSeconds(stock()));
}

void testSmallVentCaseImprovesButStillFails() {
  CoolingPrediction p = predictCooling(smallVents(), stock());
  CHECK(p.valid);
  CHECK(p.completedCycles > 5);
  CHECK(p.completedCycles < 10);
  CHECK(!p.meetsTarget);
  CHECK(p.coolingFactor > 1.0f);
}

void testMoreAirflowNeverReducesCycles() {
  int previous = -1;
  for (float lpm = 0.0f; lpm <= 20.0f; lpm += 1.0f) {
    GrinderConfig config = {"sweep", 1500.0f, 40.0f, lpm};
    CoolingPrediction p = predictCooling(config, stock());
    CHECK(p.valid);
    CHECK(p.completedCycles >= previous);
    previous = p.completedCycles;
  }
}

void testMoreVentAreaNeverReducesCycles() {
  int previous = -1;
  for (float area = 0.0f; area <= 80.0f; area += 5.0f) {
    GrinderConfig config = {"sweep", 1500.0f, area, 0.0f};
    CoolingPrediction p = predictCooling(config, stock());
    CHECK(p.valid);
    CHECK(p.completedCycles >= previous);
    previous = p.completedCycles;
  }
}

void testNoVentsNoFanFails() {
  GrinderConfig sealed = {"sealed", 1500.0f, 0.0f, 0.0f};
  CoolingPrediction p = predictCooling(sealed, stock());
  CoolingPrediction stockPrediction = predictCooling(stock(), stock());
  CHECK(p.valid);
  CHECK(p.completedCycles <= stockPrediction.completedCycles);
  CHECK(!p.meetsTarget);
}

void testHugeFanNeverOverheats() {
  GrinderConfig wind = {"wind", 420.0f, 40.0f, 200.0f};
  CoolingPrediction p = predictCooling(wind, stock());
  CHECK(p.valid);
  CHECK(p.continuous);
  CHECK(!p.limitReached);
  CHECK(p.completedCycles == CoolingConstants::kMaxCycles);
  CHECK(p.meetsTarget);
}

void testInvalidGeometryIsRejected() {
  GrinderConfig zeroVolume = {"bad", 0.0f, 40.0f, 5.0f};
  GrinderConfig negativeVent = {"bad", 1500.0f, -1.0f, 5.0f};
  CHECK(!predictCooling(zeroVolume, stock()).valid);
  CHECK(!predictCooling(negativeVent, stock()).valid);
  CHECK(!predictCooling(zeroVolume, stock()).meetsTarget);
}

void testThermalHelpersAreConsistent() {
  CHECK_NEAR(heatPerCycleJ(), 1380.0f, 0.1f);
  CHECK_NEAR(tauSeconds(stock()),
             CoolingConstants::kThermalCapacityJPerK / effectiveH_WPerK(stock()),
             0.01f);
  CHECK_NEAR(totalFlowCm3Min(stock()), 0.0f, 0.001f);
  CHECK(totalFlowCm3Min(prototype()) > 0.0f);
  CHECK(totalFlowCm3Min(prototype()) > totalFlowCm3Min(stock()));
  CHECK(effectiveH_WPerK(prototype()) > effectiveH_WPerK(stock()));
}

void testIterationTwoValues() {
  const GrinderConfig& iter2Vents = TestCases::kIteration2Cases[1];
  const GrinderConfig& iter2Fan = TestCases::kIteration2Cases[2];

  CoolingPrediction vents = predictCooling(iter2Vents, stock());
  CHECK(vents.valid);
  CHECK(vents.completedCycles == 13);
  CHECK(vents.meetsTarget);

  CoolingPrediction fan = predictCooling(iter2Fan, stock());
  CHECK(fan.valid);
  CHECK(fan.completedCycles == 15);
  CHECK(fan.meetsTarget);

  // Iteration 2 must be at least as good as Iteration 1's best case.
  CHECK(fan.completedCycles > predictCooling(prototype(), stock()).completedCycles);
}

void testReportContainsPlanSampleLines() {
  StringSink sink;
  const GrinderConfig& baseline = stock();
  int total = 0;
  int passed = 0;
  printHeader(sink, baseline);
  for (int iter = 0; iter < TestCases::kIterationCount; ++iter) {
    const TestCases::TestIteration& iteration = TestCases::kIterations[iter];
    int iterationPassed = 0;
    printIterationTitle(sink, iter + 1);
    for (int i = 0; i < iteration.caseCount; ++i) {
      CoolingPrediction p = predictCooling(iteration.cases[i], baseline);
      printCase(sink, i + 1, iteration.cases[i], p);
      ++total;
      if (p.meetsTarget) {
        ++passed;
        ++iterationPassed;
      }
    }
    printIterationSummary(sink, iter + 1, iteration.caseCount, iterationPassed);
  }
  printSummary(sink, total, passed);

  CHECK(sink.text.find("Predicted Consecutive Cycles: 11") != std::string::npos);
  CHECK(sink.text.find("Predicted Consecutive Cycles: 13") != std::string::npos);
  CHECK(sink.text.find("Predicted Consecutive Cycles: 15") != std::string::npos);
  CHECK(sink.text.find("PASS: Meets D6 Target") != std::string::npos);
  CHECK(sink.text.find("FAIL: Below D6 Target") != std::string::npos);
  CHECK(sink.text.find("Iteration 1: 1 of 3 cases meet the D6 target") !=
        std::string::npos);
  CHECK(sink.text.find("Iteration 2: 2 of 3 cases meet the D6 target") !=
        std::string::npos);
  CHECK(sink.text.find("Overall: 3 of 6 cases meet the D6 target") !=
        std::string::npos);
}

}  // namespace

int main() {
  testStockBaselineReproducesFiveCycles();
  testPrototypeMeetsTargetAtElevenCycles();
  testSmallVentCaseImprovesButStillFails();
  testMoreAirflowNeverReducesCycles();
  testMoreVentAreaNeverReducesCycles();
  testNoVentsNoFanFails();
  testHugeFanNeverOverheats();
  testInvalidGeometryIsRejected();
  testThermalHelpersAreConsistent();
  testIterationTwoValues();
  testReportContainsPlanSampleLines();

  if (g_failures == 0) {
    std::printf("PASS: %d checks\n", g_checks);
    return EXIT_SUCCESS;
  }
  std::printf("FAILED: %d of %d checks\n", g_failures, g_checks);
  return EXIT_FAILURE;
}
