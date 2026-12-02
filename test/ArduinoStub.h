#pragma once

// Minimal Arduino API stub so the real .ino sketch can be compiled and run on
// a normal PC. Only the pieces this sketch uses are implemented.

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>

const int A0 = 14;

class HardwareSerial {
 public:
  void begin(unsigned long) {}
  void print(const char* text) { output += text; }
  void print(float value, int decimals = 2) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.*f",
                  decimals < 0 ? 0 : (decimals > 6 ? 6 : decimals),
                  static_cast<double>(value));
    output += buffer;
  }
  void print(int value) { output += std::to_string(value); }
  void print(unsigned long value) { output += std::to_string(value); }
  void println() { output += '\n'; }
  void println(const char* text) {
    output += text;
    output += '\n';
  }
  void println(float value, int decimals = 2) {
    print(value, decimals);
    println();
  }
  void println(int value) {
    print(value);
    println();
  }
  void println(unsigned long value) {
    print(value);
    println();
  }

  std::string output;
};

static HardwareSerial Serial;

inline int analogRead(int) { return 0; }
inline void delay(unsigned long) {}
inline unsigned long millis() { return 0; }
