#pragma once
#include <stdint.h>

// Pure integer motion mathematics; independent of Arduino.
namespace motion {
inline uint32_t target(uint32_t steps, uint16_t parts, uint16_t index) {
    return static_cast<uint32_t>((uint64_t(steps) * index + parts / 2u) / parts);
}
inline uint32_t segment(uint32_t steps, uint16_t parts, uint16_t index) {
    return target(steps, parts, index + 1u) - target(steps, parts, index);
}
// Precondition: denominator > 0, remainder and phase < denominator.
// Overflow-free addition, even when denominator is near UINT32_MAX.
inline uint32_t advance(uint32_t whole, uint32_t remainder,
                        uint32_t denominator, uint32_t &phase) {
    if (remainder && phase >= denominator - remainder) {
        phase -= denominator - remainder;
        return whole + 1u;
    }
    phase += remainder;
    return whole;
}
inline uint32_t rpm(uint32_t pulses, uint32_t elapsedMs, uint32_t pulsesPerTurn) {
    if (!elapsedMs || !pulsesPerTurn) return 0;
    uint64_t value = uint64_t(pulses) * 60000u / (uint64_t(elapsedMs) * pulsesPerTurn);
    return value > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(value);
}
}
