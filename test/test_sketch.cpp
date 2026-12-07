// Compiles the real sketch with an Arduino stub and checks its Serial output.
// This is the closest thing to "running it" without the board attached.

#include <cstdio>
#include <cstdlib>
#include <string>

#include "ArduinoStub.h"
#include "../D8_Grinder_Cooling.ino"

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const char* expression, int line) {
  ++g_checks;
  if (!condition) {
    ++g_failures;
    std::printf("FAIL sketch_test:%d  %s\n", line, expression);
  }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

bool contains(const std::string& text, const char* needle) {
  return text.find(needle) != std::string::npos;
}

}  // namespace

int main() {
  setup();  // runs the same code path the board executes

  const std::string& out = Serial.output;

  CHECK(contains(out, "=== D8 Cooling Model - Coffee Grinder Shell ==="));
  CHECK(contains(out, "--- Iteration 1 ---"));
  CHECK(contains(out, "--- Iteration 2 ---"));
  CHECK(contains(out, "Case 1: Stock shell (baseline)"));
  CHECK(contains(out, "Case 2: Iteration 1 - 25 cm^2 vents + 65 LPM fan"));
  CHECK(contains(out, "Case 3: Iteration 1 - 40 cm^2 vents + 95 LPM fan"));
  CHECK(contains(out, "Case 2: Iteration 2 - 45 cm^2 vents + 100 LPM fan"));
  CHECK(contains(out, "Case 3: Iteration 2 - 40 cm^2 vents + 110 LPM fan"));
  CHECK(contains(out, "Predicted Consecutive Cycles: 5"));
  CHECK(contains(out, "Predicted Consecutive Cycles: 11"));
  CHECK(contains(out, "Predicted Consecutive Cycles: 13"));
  CHECK(contains(out, "Predicted Consecutive Cycles: 15"));
  CHECK(contains(out, "PASS: Meets D6 Target"));
  CHECK(contains(out, "FAIL: Below D6 Target"));
  CHECK(contains(out, "Iteration 1: 1 of 3 cases meet the D6 target"));
  CHECK(contains(out, "Iteration 2: 2 of 3 cases meet the D6 target"));
  CHECK(contains(out, "Overall: 3 of 6 cases meet the D6 target"));
  CHECK(contains(out, "Model run complete."));

  if (g_failures == 0) {
    std::printf("PASS: %d sketch checks\n", g_checks);
    return EXIT_SUCCESS;
  }
  std::printf("FAILED: %d of %d sketch checks\n", g_failures, g_checks);
  return EXIT_FAILURE;
}
