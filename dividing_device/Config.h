#pragma once
#include <stdint.h>

// Match these values to the real motor, microstep switches and transmission.
constexpr uint32_t MOTOR_FULL_STEPS = 200;
constexpr uint32_t MICROSTEPS = 8;
constexpr uint32_t REDUCTION = 1;           // motor turns per workpiece turn
constexpr uint32_t ENCODER_PULSES = 500;    // rising edges per spindle turn
// Number of starts (threads) on the hob, selectable in the menu.
constexpr uint8_t DEFAULT_HOB_STARTS = 1, MIN_HOB_STARTS = 1, MAX_HOB_STARTS = 8;
static_assert(DEFAULT_HOB_STARTS >= MIN_HOB_STARTS && DEFAULT_HOB_STARTS <= MAX_HOB_STARTS,
              "Invalid default hob start count");
constexpr uint16_t MIN_TEETH = 6, MAX_TEETH = 360;
constexpr uint16_t MIN_PARTS = 2, MAX_PARTS = 360;
constexpr bool ENABLE_ACTIVE_HIGH = true; // verify the actual driver polarity
constexpr bool CW_HIGH = true;

// One timer tick = 100 us. Gear uses one high and >= one low tick.
// These are commanded pulse-rate limits, NOT measured machine ratings.
constexpr uint16_t TICK_HZ = 10000;
constexpr uint8_t START_PERIOD = 20;       // 500 steps/s
constexpr uint8_t FAST_PERIOD = 5;         // 2000 steps/s (index/jog)
constexpr uint8_t RAMP_EVERY = 16;         // pulses per speed adjustment
constexpr uint8_t ENABLE_SETTLE_TICKS = 20;
constexpr uint32_t GEAR_BACKLOG_LIMIT = 32;

constexpr uint64_t STEPS_WIDE = uint64_t(MOTOR_FULL_STEPS) * MICROSTEPS * REDUCTION;
static_assert(MOTOR_FULL_STEPS && MICROSTEPS && REDUCTION && ENCODER_PULSES,
              "Motion configuration must be positive");
static_assert(uint64_t(MOTOR_FULL_STEPS) * MICROSTEPS <= UINT32_MAX,
              "Motor pulses per revolution exceed uint32_t");
static_assert(STEPS_WIDE >= MAX_PARTS && STEPS_WIDE <= UINT32_MAX,
              "Steps per revolution must cover all divisions and fit uint32_t");
static_assert(uint64_t(ENCODER_PULSES) * MAX_TEETH <= UINT32_MAX,
              "Electronic gear denominator overflows");
static_assert(START_PERIOD > FAST_PERIOD && FAST_PERIOD >= 2 && RAMP_EVERY > 0,
              "Invalid ramp configuration");
static_assert(GEAR_BACKLOG_LIMIT > 0 && GEAR_BACKLOG_LIMIT < UINT32_MAX,
              "Invalid backlog limit");
constexpr uint32_t MOTOR_STEPS = static_cast<uint32_t>(STEPS_WIDE);
