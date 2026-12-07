#pragma once

// Each cycle adds heat, the shell cools between cycles, cutout at 55 K rise.

namespace CoolingConstants {
constexpr float kBaselineCycles = 5.0f;   // measured stock baseline
constexpr float kTargetCycles = 10.0f;    // D6 target
constexpr int kMaxCycles = 99;

constexpr float kThermalCapacityJPerK = 125.0f;
constexpr float kMotorPowerW = 150.0f;
constexpr float kGrindSeconds = 20.0f;
constexpr float kHeatRetention = 0.46f;
constexpr float kGapSeconds = 45.0f;
constexpr float kLimitRiseK = 55.0f;

constexpr float kNaturalH_WPerK = 0.1077f;
constexpr float kFlowH_WPerKPerAcm = 0.04347f;
constexpr float kPassiveDraftCmPerMin = 30.0f;
constexpr float kFanUtilisation = 0.032f;
}  // namespace CoolingConstants

struct GrinderConfig {
  const char* label;
  float enclosureVolumeCm3;
  float ventAreaCm2;
  float fanFlowLpm;
};

struct CoolingPrediction {
  bool valid;
  int completedCycles;
  bool limitReached;
  bool continuous;
  bool meetsTarget;
  float coolingFactor;
  float airChangesPerMin;
  float tauSeconds;
  float peakRiseK;
  float steadyRiseK;
};

float heatPerCycleJ();
float passiveFlowCm3Min(const GrinderConfig& config);
float totalFlowCm3Min(const GrinderConfig& config);
float airChangesPerMin(const GrinderConfig& config);
float effectiveH_WPerK(const GrinderConfig& config);
float tauSeconds(const GrinderConfig& config);

CoolingPrediction predictCooling(const GrinderConfig& config,
                                 const GrinderConfig& baseline);
