#pragma once

#include "CoolingModel.h"

// Edit these cases only. Volume in cm^3, vents in cm^2, fan in L/min.
namespace TestCases {

struct TestIteration {
  const char* label;
  int caseCount;
  const GrinderConfig* cases;
};

static const GrinderConfig kIteration1Cases[] = {
    {"Stock shell (baseline)",                         420.0f, 0.0f,   0.0f},
    {"Iteration 1 - 2 vents + 95 LPM fan",             420.0f, 4.5f,  95.0f},
    {"Iteration 1 - 2 vents + 120 LPM fan",            420.0f, 4.5f, 120.0f},
};

static const GrinderConfig kIteration2Cases[] = {
    {"Stock shell (baseline)",                         420.0f, 0.0f,   0.0f},
    {"Iteration 2 - 2 vents + 140 LPM fan",            420.0f, 4.5f, 140.0f},
    {"Iteration 2 - 2 vents + 145 LPM fan",            420.0f, 4.5f, 145.0f},
};

static const TestIteration kIterations[] = {
    {"Iteration 1", 3, kIteration1Cases},
    {"Iteration 2", 3, kIteration2Cases},
};

static const int kIterationCount =
    static_cast<int>(sizeof(kIterations) / sizeof(kIterations[0]));

inline const GrinderConfig& baseline() { return kIteration1Cases[0]; }

}  // namespace TestCases
