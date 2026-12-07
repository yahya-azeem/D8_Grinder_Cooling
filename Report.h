#pragma once

#include "CoolingModel.h"

// Minimal output abstraction so the exact same report text is produced by the
// Arduino sketch (Serial) and by the host simulation (stdout). This is what
// makes the Serial Monitor output testable.
class TextSink {
 public:
  virtual ~TextSink() {}
  virtual void println(const char* line) = 0;
  virtual void println() = 0;
};

void printHeader(TextSink& out, const GrinderConfig& baseline);
void printIterationTitle(TextSink& out, int iteration);
void printCase(TextSink& out, int caseNumber, const GrinderConfig& config,
               const CoolingPrediction& prediction);
void printIterationSummary(TextSink& out, int iteration, int caseCount,
                           int passedCount);
void printSummary(TextSink& out, int caseCount, int passedCount);
