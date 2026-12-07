// Host-side simulation of the sketch: prints exactly what the Serial Monitor
// would show, without needing the board.
//
// Default: runs the three Iteration 1 cases.
// With overrides: runs one custom case, e.g.
//   ./build/simulate --volume 1200 --vents 34.5 --fan 95 --label "Measured CAD"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "CoolingModel.h"
#include "Report.h"
#include "TestCases.h"

class StdoutSink : public TextSink {
 public:
  void println(const char* line) override { std::puts(line); }
  void println() override { std::puts(""); }
};

namespace {

void usage(const char* program) {
  std::printf(
      "Usage: %s [--volume CM3] [--vents CM2] [--fan LPM] [--label TEXT]\n"
      "  No arguments runs the three planned Iteration 1 cases.\n"
      "  Any argument runs a single custom case against the stock baseline.\n",
      program);
}

bool parseFloat(const char* text, float* out) {
  if (text == nullptr || *text == '\0') return false;
  char* end = nullptr;
  const float value = std::strtof(text, &end);
  if (end == text || *end != '\0') return false;
  *out = value;
  return true;
}

int runCases(TextSink& out) {
  const GrinderConfig& baseline = TestCases::baseline();
  int passed = 0;
  int total = 0;

  printHeader(out, baseline);

  for (int iter = 0; iter < TestCases::kIterationCount; ++iter) {
    const TestCases::TestIteration& iteration = TestCases::kIterations[iter];
    int iterationPassed = 0;

    printIterationTitle(out, iter + 1);

    for (int i = 0; i < iteration.caseCount; ++i) {
      const GrinderConfig& config = iteration.cases[i];
      CoolingPrediction prediction = predictCooling(config, baseline);
      printCase(out, i + 1, config, prediction);
      ++total;
      if (prediction.meetsTarget) {
        ++passed;
        ++iterationPassed;
      }
    }

    printIterationSummary(out, iter + 1, iteration.caseCount, iterationPassed);
  }

  printSummary(out, total, passed);
  return EXIT_SUCCESS;
}

}  // namespace

int main(int argc, char** argv) {
  StdoutSink out;

  if (argc == 1) {
    return runCases(out);
  }

  GrinderConfig custom = {"Measured CAD", 420.0f, 25.0f, 65.0f};
  for (int i = 1; i < argc; ++i) {
    const char* arg = argv[i];
    const bool hasValue = (i + 1 < argc);

    if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
      usage(argv[0]);
      return EXIT_SUCCESS;
    } else if (std::strcmp(arg, "--volume") == 0 && hasValue) {
      if (!parseFloat(argv[++i], &custom.enclosureVolumeCm3)) {
        std::printf("Invalid --volume value\n");
        return EXIT_FAILURE;
      }
    } else if (std::strcmp(arg, "--vents") == 0 && hasValue) {
      if (!parseFloat(argv[++i], &custom.ventAreaCm2)) {
        std::printf("Invalid --vents value\n");
        return EXIT_FAILURE;
      }
    } else if (std::strcmp(arg, "--fan") == 0 && hasValue) {
      if (!parseFloat(argv[++i], &custom.fanFlowLpm)) {
        std::printf("Invalid --fan value\n");
        return EXIT_FAILURE;
      }
    } else if (std::strcmp(arg, "--label") == 0 && hasValue) {
      custom.label = argv[++i];
    } else {
      std::printf("Unknown or incomplete option: %s\n", arg);
      usage(argv[0]);
      return EXIT_FAILURE;
    }
  }

  const GrinderConfig& baseline = TestCases::baseline();
  printHeader(out, baseline);
  printCase(out, 1, custom, predictCooling(custom, baseline));
  printSummary(out, 1, predictCooling(custom, baseline).meetsTarget ? 1 : 0);
  return EXIT_SUCCESS;
}
