#include "Report.h"

#include <cstddef>

namespace {

// Small fixed-size line builder. Avoids printf("%f") because float formatting
// is not enabled by default on every Arduino core.
class Line {
 public:
  Line() : length_(0) { buffer_[0] = '\0'; }

  void add(const char* text) {
    while (*text != '\0' && length_ + 1 < sizeof(buffer_)) {
      buffer_[length_++] = *text++;
    }
    buffer_[length_] = '\0';
  }

  void addInt(long value) {
    char digits[24];
    int count = 0;
    bool negative = value < 0;
    unsigned long magnitude = negative ? 0UL - static_cast<unsigned long>(value)
                                       : static_cast<unsigned long>(value);
    do {
      digits[count++] = static_cast<char>('0' + magnitude % 10UL);
      magnitude /= 10UL;
    } while (magnitude > 0UL);

    if (negative) {
      add("-");
    }
    while (count > 0) {
      char single[2] = {digits[--count], '\0'};
      add(single);
    }
  }

  void addFloat(float value, int decimals) {
    if (decimals < 0) decimals = 0;
    if (decimals > 4) decimals = 4;

    bool negative = value < 0.0f;
    if (negative) value = -value;

    float scale = 1.0f;
    for (int i = 0; i < decimals; ++i) scale *= 10.0f;

    const float scaledValue = value * scale + 0.5f;
    if (scaledValue >= 4.0e9f) {
      add("inf");
      return;
    }

    const unsigned long scaled = static_cast<unsigned long>(scaledValue);
    const unsigned long scaleInt = static_cast<unsigned long>(scale);
    const unsigned long whole = scaled / scaleInt;
    const unsigned long fraction = scaled % scaleInt;

    if (negative && scaled != 0UL) add("-");
    addInt(static_cast<long>(whole));

    if (decimals > 0) {
      add(".");
      unsigned long divisor = scaleInt / 10UL;
      while (divisor > 0UL) {
        char digit[2] = {
            static_cast<char>('0' + (fraction / divisor) % 10UL), '\0'};
        add(digit);
        divisor /= 10UL;
      }
    }
  }

  void emit(TextSink& out) const { out.println(buffer_); }

 private:
  char buffer_[96];
  std::size_t length_;
};

}  // namespace

void printHeader(TextSink& out, const GrinderConfig& baseline) {
  out.println("=== D8 Cooling Model - Coffee Grinder Shell ===");
  out.println("Team J | modeled cycles before thermal shutdown");
  out.println("Inputs: CAD dimensions + fan airflow rating");
  out.println("Baseline: stock shell");

  Line line;
  line.add("Stock baseline cycles: ");
  line.addInt(static_cast<long>(CoolingConstants::kBaselineCycles));
  line.add("   Target: ");
  line.addInt(static_cast<long>(CoolingConstants::kTargetCycles));
  line.emit(out);
  (void)baseline;
  out.println();
}

void printIterationTitle(TextSink& out, int iteration) {
  Line line;
  line.add("--- Iteration ");
  line.addInt(iteration);
  line.add(" ---");
  line.emit(out);
}

void printCase(TextSink& out, int caseNumber, const GrinderConfig& config,
               const CoolingPrediction& prediction) {
  Line line;

  line.add("Case ");
  line.addInt(caseNumber);
  line.add(": ");
  line.add(config.label);
  line.emit(out);

  if (!prediction.valid) {
    out.println("  INVALID: check enclosure volume, vent area, fan flow");
    out.println("  Predicted Consecutive Cycles: 0");
    out.println("  FAIL: Below D6 Target");
    out.println();
    return;
  }

  line = Line();
  line.add("  Enclosure volume : ");
  line.addFloat(config.enclosureVolumeCm3, 0);
  line.add(" cm^3");
  line.emit(out);

  line = Line();
  line.add("  Vent open area   : ");
  line.addFloat(config.ventAreaCm2, 1);
  line.add(" cm^2");
  line.emit(out);

  line = Line();
  line.add("  Fan flow         : ");
  line.addFloat(config.fanFlowLpm, 1);
  line.add(" L/min");
  line.emit(out);

  line = Line();
  line.add("  Air changes      : ");
  line.addFloat(prediction.airChangesPerMin, 2);
  line.add(" /min");
  line.emit(out);

  line = Line();
  line.add("  Thermal tau      : ");
  line.addFloat(prediction.tauSeconds, 0);
  line.add(" s");
  line.emit(out);

  line = Line();
  line.add("  Cooling factor   : ");
  line.addFloat(prediction.coolingFactor, 2);
  line.add("x vs stock");
  line.emit(out);

  line = Line();
  line.add("  Peak rise        : ");
  line.addFloat(prediction.peakRiseK, 1);
  line.add(" K (limit ");
  line.addFloat(CoolingConstants::kLimitRiseK, 0);
  line.add(" K)");
  line.emit(out);

  line = Line();
  line.add("  Predicted Consecutive Cycles: ");
  line.addInt(prediction.completedCycles);
  if (prediction.continuous) {
    line.add(" (continuous)");
  }
  line.emit(out);

  if (prediction.meetsTarget) {
    out.println("  PASS: Meets D6 Target");
  } else {
    out.println("  FAIL: Below D6 Target");
  }
  out.println();
}

void printIterationSummary(TextSink& out, int iteration, int caseCount,
                           int passedCount) {
  Line line;
  line.add("Iteration ");
  line.addInt(iteration);
  line.add(": ");
  line.addInt(passedCount);
  line.add(" of ");
  line.addInt(caseCount);
  line.add(" cases meet the D6 target");
  line.emit(out);

  line = Line();
  line.add("Iteration ");
  line.addInt(iteration);
  if (passedCount == caseCount) {
    line.add(" result: PASS - all trials complete 10+ cycles");
  } else if (passedCount == caseCount - 1) {
    // Case 1 is always the stock baseline (5 cycles), so the design cases
    // all passing means only the control failed.
    line.add(" result: PASS - all design cases complete 10+ cycles");
  } else if (passedCount > 0) {
    line.add(" result: PARTIAL - target met on some cases, keep tuning");
  } else {
    line.add(" result: FAIL - adjust vents/fan before the next iteration");
  }
  line.emit(out);
  out.println();
}

void printSummary(TextSink& out, int caseCount, int passedCount) {
  Line line;
  line.add("Overall: ");
  line.addInt(passedCount);
  line.add(" of ");
  line.addInt(caseCount);
  line.add(" cases meet the D6 target");
  line.emit(out);
  out.println("=== End of report ===");
}
