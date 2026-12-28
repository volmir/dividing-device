#pragma once
#include <stdint.h>
#include <cassert>
constexpr uint8_t A0 = 14, LOW = 0, HIGH = 1, INPUT_PULLUP = 2, OUTPUT = 1, RISING = 3;
extern uint32_t mockMillis;
extern uint64_t mockPulses;
extern uint8_t mockPins[70];
extern int mockKey;
extern uint8_t mockStepPin;
inline void digitalWrite(uint8_t pin, uint8_t value) {
    assert(pin < 70);
    if (pin == mockStepPin && value && !mockPins[pin]) ++mockPulses;
    mockPins[pin] = value;
}
inline void pinMode(uint8_t pin, uint8_t) { assert(pin < 70); }
inline int analogRead(uint8_t) { return mockKey; }
inline uint32_t millis() { return mockMillis; }
inline uint8_t digitalPinToInterrupt(uint8_t p) { return p; }
inline void attachInterrupt(uint8_t, void (*)(), uint8_t) {}
