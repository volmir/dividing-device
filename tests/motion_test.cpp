#include "../dividing_device/MotionMath.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>

static uint64_t indexCases = 0, ratioCases = 0, ticks = 0;

static void checkIndex(uint32_t steps, uint16_t parts) {
    uint64_t sum = 0;
    for (uint16_t i = 0; i < parts; ++i) {
        uint32_t move = motion::segment(steps, parts, i);
        assert(move == steps / parts || move == steps / parts + 1u);
        sum += move;
        int64_t error = int64_t(sum * parts) - int64_t(uint64_t(i + 1u) * steps);
        assert(error * 2 <= parts && error * 2 >= -int64_t(parts));
    }
    assert(sum == steps);
    ++indexCases;
}

static void checkRatio(uint64_t numerator, uint32_t denominator, uint32_t count) {
    assert(numerator / denominator <= UINT32_MAX);
    uint32_t whole = static_cast<uint32_t>(numerator / denominator);
    uint32_t remainder = numerator % denominator, phase = 0;
    uint64_t total = 0;
    for (uint32_t i = 1; i <= count; ++i) {
        total += motion::advance(whole, remainder, denominator, phase);
        uint64_t exact = uint64_t(i) * numerator;
        assert(total == exact / denominator);
        assert(phase == exact % denominator);
    }
    ticks += count;
    ++ratioCases;
}

int main() {
    for (uint32_t s : {360u, 1600u, 4800u, 64000u, UINT32_MAX})
        for (uint16_t n = 2; n <= 360; ++n) checkIndex(s, n);

    for (uint32_t s : {1600u, 4800u, 64000u})
        for (uint32_t z = 6; z <= 360; ++z) checkRatio(s, 500u * z, 500u * z);

    // Multi-start hobbing: K physical starts, Z actual tooth count.
    // Test every K/Z combination and representative complete cycles.
    for (uint32_t s : {1600u, 4800u, 64000u})
        for (uint32_t k = 2; k <= 8; ++k)
            for (uint32_t z = 6; z <= 360; ++z)
                checkRatio(uint64_t(s) * k, 500u * z, 1000);
    for (uint32_t k = 2; k <= 8; ++k) {
        checkRatio(uint64_t(4800) * k, 500u * 24u, 500u * 24u);
        checkRatio(uint64_t(64000) * k, 500u * 13u, 500u * 13u);
    }
    checkRatio(uint64_t(UINT32_MAX) * 8u, UINT32_MAX - 1u, 100000);
    checkRatio(4800, 6500, 650000);
    checkRatio(4800, 3000, 3000);
    checkRatio(UINT32_MAX, UINT32_MAX - 1u, 100000);
    checkRatio(UINT32_MAX - 1u, UINT32_MAX, 100000);
    checkRatio(UINT32_MAX, 1, 100);
    std::mt19937 rng(2020);
    for (int i = 0; i < 1000; ++i) {
        checkIndex(360u + rng() % (UINT32_MAX - 360u), 2u + rng() % 359u);
        uint32_t d = rng(); if (!d) d = 1;
        checkRatio(rng(), d, 1000);
    }
    assert(motion::rpm(500, 1000, 500) == 60);
    assert(motion::rpm(250, 250, 500) == 120);
    assert(motion::rpm(600, 300, 500) == 240);
    assert(motion::rpm(0, 250, 500) == 0);
    assert(motion::rpm(500, 0, 500) == 0);
    assert(motion::rpm(uint32_t(25) - uint32_t(UINT32_MAX - 24), 100, 500) == 60);
    std::cout << "PASS: " << indexCases << " index cases; " << ratioCases
              << " ratio cases; " << ticks << " encoder ticks; RPM checks\n";
}
