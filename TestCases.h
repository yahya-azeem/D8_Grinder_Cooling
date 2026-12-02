#pragma once

#include "CoolingModel.h"

// The three Iteration 1 trials required by the plan (3 cases per iteration).
// Case 1 is the measured stock baseline; Cases 2 and 3 are modeled CAD/fan
// configurations. Edit these numbers to test new vent / fan geometry.
namespace TestCases {

static const GrinderConfig kCases[] = {
    // Measured from ECS1210_A.stl (shell envelope minus shell material and
    // internals). Replace the volume if OnShape reports a different enclosed
    // volume. Stock shell has no ventilation openings: vent = 0.
    // label                                       volume   vent   fan
    {"Stock shell (baseline)",                     420.0f,   0.0f,  0.0f},
    {"Iteration 1 - 25 cm^2 vents + 65 LPM fan",   420.0f,  25.0f, 65.0f},
    {"Prototype - 40 cm^2 vents + 95 LPM fan",     420.0f,  40.0f, 95.0f},
};

static const int kCount = static_cast<int>(sizeof(kCases) / sizeof(kCases[0]));

inline const GrinderConfig& baseline() { return kCases[0]; }

}  // namespace TestCases
