#pragma once
// Minimal host-side stand-in for Arduino.h: recorded pin writes and a test-controlled clock.
#include <stdint.h>
#include <vector>

typedef uint8_t byte;
#define OUTPUT 1
#define HIGH 1
#define LOW 0

struct PinEvent {
  int pin;
  int value;
  unsigned long at;  // millis() when written
};

namespace shim {
inline std::vector<PinEvent>& pinLog() { static std::vector<PinEvent> v; return v; }
inline unsigned long& clockMillis() { static unsigned long ms = 0; return ms; }
inline void reset() { pinLog().clear(); clockMillis() = 0; }
}  // namespace shim

inline void pinMode(int, int) {}
inline void digitalWrite(int pin, int value) { shim::pinLog().push_back({pin, value, shim::clockMillis()}); }
inline unsigned long millis() { return shim::clockMillis(); }
