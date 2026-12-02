#include "CoolingModel.h"

#include <cmath>

namespace {

bool isPositiveFinite(float value) {
  return value > 0.0f && value < 1.0e9f;
}

}  // namespace

float heatPerCycleJ() {
  return CoolingConstants::kMotorPowerW * CoolingConstants::kGrindSeconds *
         CoolingConstants::kHeatRetention;
}

float passiveFlowCm3Min(const GrinderConfig& config) {
  if (config.ventAreaCm2 <= 0.0f) {
    return 0.0f;
  }
  return CoolingConstants::kPassiveDraftCmPerMin * config.ventAreaCm2;
}

float totalFlowCm3Min(const GrinderConfig& config) {
  const float fanFlow =
      (config.fanFlowLpm > 0.0f)
          ? config.fanFlowLpm * 1000.0f * CoolingConstants::kFanUtilisation
          : 0.0f;
  return passiveFlowCm3Min(config) + fanFlow;
}

float airChangesPerMin(const GrinderConfig& config) {
  if (!isPositiveFinite(config.enclosureVolumeCm3)) {
    return 0.0f;
  }
  return totalFlowCm3Min(config) / config.enclosureVolumeCm3;
}

float effectiveH_WPerK(const GrinderConfig& config) {
  return CoolingConstants::kNaturalH_WPerK +
         CoolingConstants::kFlowH_WPerKPerAcm * airChangesPerMin(config);
}

float tauSeconds(const GrinderConfig& config) {
  const float h = effectiveH_WPerK(config);
  if (!isPositiveFinite(h)) {
    return 0.0f;
  }
  return CoolingConstants::kThermalCapacityJPerK / h;
}

CoolingPrediction predictCooling(const GrinderConfig& config,
                                 const GrinderConfig& baseline) {
  CoolingPrediction result = {};

  // Reject geometry that cannot be modeled instead of dividing by zero.
  if (!isPositiveFinite(config.enclosureVolumeCm3) ||
      config.ventAreaCm2 < 0.0f || config.fanFlowLpm < 0.0f) {
    return result;
  }

  result.airChangesPerMin = airChangesPerMin(config);
  result.tauSeconds = tauSeconds(config);
  if (!isPositiveFinite(result.tauSeconds)) {
    return result;
  }

  const float risePerCycle =
      heatPerCycleJ() / CoolingConstants::kThermalCapacityJPerK;
  const float coolingFactor =
      expf(-CoolingConstants::kGapSeconds / result.tauSeconds);

  result.steadyRiseK = risePerCycle / (1.0f - coolingFactor);
  result.valid = true;

  const float baselineH = effectiveH_WPerK(baseline);
  result.coolingFactor =
      isPositiveFinite(baselineH) ? effectiveH_WPerK(config) / baselineH : 0.0f;

  // If even the infinite-cycle asymptote stays under the limit, the grinder
  // never shuts down from heat.
  if (result.steadyRiseK < CoolingConstants::kLimitRiseK) {
    result.continuous = true;
    result.completedCycles = CoolingConstants::kMaxCycles;
    result.meetsTarget = true;
    result.peakRiseK = result.steadyRiseK;
    return result;
  }

  float cooledRise = 0.0f;  // temperature rise after the previous cycle's cooldown
  for (int cycle = 1; cycle <= CoolingConstants::kMaxCycles; ++cycle) {
    const float peak = cooledRise + risePerCycle;

    // The cutout trips during this cycle, so only the previous ones completed.
    if (peak >= CoolingConstants::kLimitRiseK) {
      result.completedCycles = cycle - 1;
      result.peakRiseK = peak;
      result.limitReached = true;
      break;
    }

    cooledRise = peak * coolingFactor;
    result.completedCycles = cycle;
    result.peakRiseK = peak;
  }

  result.meetsTarget =
      result.completedCycles >= static_cast<int>(CoolingConstants::kTargetCycles);
  return result;
}
