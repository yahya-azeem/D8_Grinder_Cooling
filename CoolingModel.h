#pragma once

// ---------------------------------------------------------------------------
// D8 Grinder Cooling Model
// Team J - coffee grinder shell redesign (vents + cooling fan)
//
// Pure C++ thermal model with no Arduino dependencies so it can be unit
// tested on a laptop and reused by the sketch unchanged.
//
// Model summary
// -------------
// A lumped thermal model:
//   * each grinding cycle deposits Q_cycle joules into the motor/shell
//     -> temperature rise dT = Q_cycle / C
//   * between cycles the shell cools for kGapSeconds
//     -> cooling factor f = exp(-gap / tau)
//   * tau = C / h_eff, where h_eff grows with airflow through the shell
//   * the grinder is predicted to stop once the rise reaches kLimitRiseK
//
// Constants were calibrated so the stock shell reproduces the measured
// D6 baseline of 5 cycles. The fan/vent cases then follow from geometry and
// fan specs, which is what the prototype plan asks the code to model.
// ---------------------------------------------------------------------------

namespace CoolingConstants {
constexpr float kBaselineCycles = 5.0f;    // measured D6 baseline (stock shell)
constexpr float kTargetCycles = 10.0f;     // D6 target
constexpr int   kMaxCycles = 99;           // reporting cap for "never overheats"

constexpr float kThermalCapacityJPerK = 125.0f;  // lumped motor + shell mass
constexpr float kMotorPowerW = 150.0f;           // typical small burr grinder
constexpr float kGrindSeconds = 20.0f;           // one grinding cycle
constexpr float kHeatRetention = 0.46f;          // fraction of heat kept in the motor
constexpr float kGapSeconds = 45.0f;             // idle time between cycles

constexpr float kLimitRiseK = 55.0f;             // rise at which the thermal cutout trips

constexpr float kNaturalH_WPerK = 0.1077f;       // shell convection, no airflow
constexpr float kFlowH_WPerKPerAcm = 0.04347f;   // added h per air change / minute
constexpr float kPassiveDraftCmPerMin = 30.0f;   // passive flow per cm^2 of vent

// Only part of a fan's free-air rating actually moves air across the motor
// inside a small shell. Calibrated against the measured shell geometry so a
// 65 LPM fan predicts ~7 cycles and a 95 LPM fan ~11.
constexpr float kFanUtilisation = 0.032f;
}  // namespace CoolingConstants

// One prototype configuration. Units are explicit in the field names.
struct GrinderConfig {
  const char* label;           // printed in the report
  float enclosureVolumeCm3;    // internal air volume from CAD
  float ventAreaCm2;           // total open vent area from CAD
  float fanFlowLpm;            // fan spec, litres per minute (0 = no fan)
};

// Everything the report needs about one modeled trial.
struct CoolingPrediction {
  bool valid;              // false for impossible geometry (e.g. zero volume)
  int completedCycles;     // cycles completed before the thermal limit trips
  bool limitReached;       // true if the model actually overheated
  bool continuous;         // true if the design never reaches the limit
  bool meetsTarget;        // completedCycles >= D6 target of 10
  float coolingFactor;     // h_eff(config) / h_eff(baseline)
  float airChangesPerMin;  // total airflow / enclosure volume
  float tauSeconds;        // thermal time constant
  float peakRiseK;         // hottest rise reached (at trip, or steady state)
  float steadyRiseK;       // asymptotic rise if cycles continued forever
};

float heatPerCycleJ();
float passiveFlowCm3Min(const GrinderConfig& config);
float totalFlowCm3Min(const GrinderConfig& config);
float airChangesPerMin(const GrinderConfig& config);
float effectiveH_WPerK(const GrinderConfig& config);
float tauSeconds(const GrinderConfig& config);

// Predicts consecutive cycles for `config` and reports the cooling
// improvement relative to `baseline` (normally the stock shell).
CoolingPrediction predictCooling(const GrinderConfig& config,
                                 const GrinderConfig& baseline);
