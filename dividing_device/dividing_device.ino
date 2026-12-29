// Electronic dividing head / electronic gear controller
// Original project: Vladimir Prokhnenko (2020). Version 2.0.0-rc.3 (2026).
// MIT License; see LICENSE. Candidate firmware: bench validation required.
#include <Arduino.h>
#include <LiquidCrystal.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdio.h>
#include <string.h>
#include "Config.h"
#include "MotionMath.h"

#if defined(ARDUINO_AVR_MEGA2560) || defined(ARDUINO_AVR_MEGA)
constexpr uint8_t STEP_PIN = 49, DIR_PIN = 47, ENABLE_PIN = 45, ENCODER_PIN = 21;
#elif defined(ARDUINO_AVR_UNO)
constexpr uint8_t STEP_PIN = 3, DIR_PIN = 11, ENABLE_PIN = 12, ENCODER_PIN = 2;
#else
#error "Supported boards: classic AVR Arduino Uno and Mega 2560"
#endif

constexpr uint8_t KEYPAD_PIN = A0;
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

enum Mode : uint8_t { IDLE, GEAR, INDEX, JOG, FAULT };
enum Page : uint8_t { GEAR_PAGE, INDEX_PAGE, JOG_PAGE, HOB_STARTS_PAGE };
enum Key : uint8_t { NONE, SELECT_KEY, PREV, NEXT, PLUS, MINUS };
volatile Mode mode = IDLE;
volatile uint32_t encoderCount = 0;
volatile uint32_t pending = 0;
volatile uint32_t gearWhole = 0, gearRemainder = 0, gearDenominator = 1, gearPhase = 0;
volatile bool stepHigh = false, indexDone = false;
volatile uint8_t waitTicks = 0, periodTicks = START_PERIOD, rampCounter = 0;

Page page = GEAR_PAGE;
uint16_t teeth = 24, parts = 4, indexPosition = 0;
uint8_t hobStarts = DEFAULT_HOB_STARTS;
bool indexSession = false, indexAborted = false, indexEndRequested = false;
Page indexExitPage = INDEX_PAGE;
bool clockwise = true;
uint32_t lastRpmTime = 0, lastEncoderCount = 0, spindleRpm = 0;
uint32_t lastDisplay = 0;
char previousRow[2][17] = {{0}, {0}};
bool displayDirty = true;

static_assert(F_CPU % (8UL * TICK_HZ) == 0, "Timer frequency must divide CPU clock");
static_assert(F_CPU / (8UL * TICK_HZ) - 1 <= UINT16_MAX, "Timer compare out of range");

Key readKey();
Key pollKey(uint32_t now);
uint16_t adjusted(uint16_t value, uint16_t minimum, uint16_t maximum, Key key);
void onKey(Key key);

void driver(bool enabled) {
    digitalWrite(ENABLE_PIN, enabled == ENABLE_ACTIVE_HIGH ? HIGH : LOW);
}

// Only the encoder ISR updates the phase while GEAR is armed.
void encoderTick() {
    ++encoderCount;
    if (mode != GEAR) return;
    uint32_t phase = gearPhase;
    uint32_t count = motion::advance(gearWhole, gearRemainder, gearDenominator, phase);
    gearPhase = phase;
    if (count > GEAR_BACKLOG_LIMIT || pending > GEAR_BACKLOG_LIMIT - count) {
        mode = FAULT;
        pending = 0;
        return;
    }
    pending += count;
}

// One 100-us tick. Falling edge is always serviced before a new rising edge.
// Timer1 exclusively owns STEP pulses. No delay or LCD work in any ISR.
ISR(TIMER1_COMPA_vect) {
    if (stepHigh) {
        digitalWrite(STEP_PIN, LOW);
        stepHigh = false;
        if (mode == INDEX && pending == 0) {
            mode = IDLE;
            indexDone = true;
        }
        if (waitTicks) --waitTicks;
        return;
    }
    if (mode == IDLE || mode == FAULT) return;
    if (waitTicks && --waitTicks) return;
    if (mode != JOG && pending == 0) return;

    digitalWrite(STEP_PIN, HIGH);
    stepHigh = true;
    if (mode != JOG) --pending;
    if (mode == GEAR) {
        waitTicks = 2;
        return;
    }

    waitTicks = periodTicks;
    if (++rampCounter >= RAMP_EVERY) {
        rampCounter = 0;
        uint32_t brakingSteps = uint32_t(START_PERIOD - periodTicks) * RAMP_EVERY;
        // Conservative staircase ramp; actual torque/acceleration must be tested.
        if (mode == INDEX && pending <= brakingSteps) {
            if (periodTicks < START_PERIOD) ++periodTicks;
        } else if (periodTicks > FAST_PERIOD &&
                   (mode == JOG || pending > brakingSteps + 2u * RAMP_EVERY)) {
            --periodTicks;
        }
    }
}

void initializeTimer() {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        TCCR1A = 0;
        TCCR1B = 0;
        TCNT1 = 0;
        OCR1A = F_CPU / (8UL * TICK_HZ) - 1;
        TIFR1 = _BV(OCF1A);
        TIMSK1 = _BV(OCIE1A);
        TCCR1B = _BV(WGM12) | _BV(CS11);
    }
}

// Abort invalidates the logical indexing origin; wait for any active pulse to fall.
void stopMotion() {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        mode = IDLE;
        pending = 0;
        indexDone = false;
    }
    driver(false);
    indexSession = false;
    indexAborted = false;
    indexEndRequested = false;
    indexExitPage = INDEX_PAGE;
    indexPosition = 0;
    displayDirty = true;
}

void startGear() {
    const uint32_t denominator = ENCODER_PULSES * uint32_t(teeth);
    // Workpiece turns K/Z per hob revolution (straight-tooth gear).
    // Only the setup division uses 64-bit arithmetic; the encoder ISR is unchanged.
    const uint64_t numerator = uint64_t(MOTOR_STEPS) * hobStarts;
    const uint64_t whole = numerator / denominator;
    const uint32_t remainder = static_cast<uint32_t>(numerator % denominator);
    // A single encoder edge must not exceed the entire pending-step budget.
    if (whole > GEAR_BACKLOG_LIMIT ||
        (whole == GEAR_BACKLOG_LIMIT && remainder)) {
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { mode = FAULT; }
        return;
    }
    driver(true);
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        pending = 0;
        gearWhole = static_cast<uint32_t>(whole);
        gearRemainder = remainder;
        gearDenominator = denominator;
        gearPhase = 0;
        waitTicks = ENABLE_SETTLE_TICKS;
        mode = GEAR;
    }
}

// Arm the current position as relative zero without generating STEP pulses.
void armIndex() {
    indexSession = true;
    indexAborted = false;
    indexEndRequested = false;
    indexPosition = 0;
    driver(true);
}

// An interrupted move has no valid commanded index. Stop pulses immediately,
// keep ENABLE asserted, and require explicit release before a new cycle.
void abortIndex() {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        mode = IDLE;
        pending = 0;
        indexDone = false;
    }
    indexAborted = true;
    displayDirty = true;
}

void requestIndexEnd(Page destination) {
    indexExitPage = destination;
    indexEndRequested = true;
    displayDirty = true;
}

void startIndex() {
    uint32_t count = motion::segment(MOTOR_STEPS, parts, indexPosition);
    driver(true);
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        pending = count;
        periodTicks = START_PERIOD;
        rampCounter = 0;
        waitTicks = ENABLE_SETTLE_TICKS;
        indexDone = false;
        mode = INDEX;
    }
}

void startJog() {
    driver(true);
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        periodTicks = START_PERIOD;
        rampCounter = 0;
        waitTicks = ENABLE_SETTLE_TICKS;
        mode = JOG;
    }
}

Key readKey() {
    int value = analogRead(KEYPAD_PIN);
    if (value < 60) return PLUS;
    if (value < 200) return PREV;
    if (value < 400) return NEXT;
    if (value < 600) return MINUS;
    if (value < 800) return SELECT_KEY;
    return NONE;
}

// Debounce all keys; only parameter adjustments repeat when held.
Key pollKey(uint32_t now) {
    static Key candidate = NONE, stable = NONE;
    static uint32_t changedAt = 0, repeatedAt = 0;
    Key raw = readKey();
    if (raw != candidate) { candidate = raw; changedAt = now; }
    if (candidate != stable && now - changedAt >= 30u) {
        stable = candidate;
        repeatedAt = now;
        return stable;
    }
    if (page != JOG_PAGE && stable == candidate && (stable == PLUS || stable == MINUS) &&
        now - repeatedAt >= 250u) {
        repeatedAt = now;
        return stable;
    }
    return NONE;
}

uint16_t adjusted(uint16_t value, uint16_t minimum, uint16_t maximum, Key key) {
    if (key == PLUS && value < maximum) return value + 1;
    if (key == MINUS && value > minimum) return value - 1;
    return value;
}

void onKey(Key key) {
    Mode current;
    bool completionPending;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { current = mode; completionPending = indexDone; }
    if (completionPending) return; // Foreground must account for the final pulse first.
    if (current == FAULT) {
        if (key == SELECT_KEY) stopMotion();
        return;
    }
    if (current != IDLE) {
        if (key == SELECT_KEY) {
            if (current == INDEX) abortIndex();
            else stopMotion();
        }
        return; // Cannot change direction, parameters or mode while moving.
    }
    if (indexSession) {
        // While an index session owns the driver, no other page or settings
        // change can release it accidentally. Explicit confirmation is required.
        if (indexEndRequested) {
            if (key == SELECT_KEY && !stepHigh) {
                Page destination = indexExitPage;
                stopMotion();
                page = destination;
            } else if (key == MINUS) {
                indexEndRequested = false; // Cancel without dropping ENABLE.
                displayDirty = true;
            }
        } else if (key == PREV || key == NEXT) {
            requestIndexEnd(key == PREV ? GEAR_PAGE : JOG_PAGE);
        } else if (key == SELECT_KEY && !stepHigh) {
            if (indexAborted || indexPosition == parts) requestIndexEnd(INDEX_PAGE);
            else startIndex();
        }
        displayDirty = true;
        return;
    }
    if (key == PREV || key == NEXT) {
        if (key == PREV && page > GEAR_PAGE) page = static_cast<Page>(page - 1);
        if (key == NEXT && page < HOB_STARTS_PAGE) page = static_cast<Page>(page + 1);
    } else if (key == SELECT_KEY) {
        // Do not restart until a prior aborted pulse has returned low.
        if (stepHigh) return;
        if (page == GEAR_PAGE) startGear();
        else if (page == INDEX_PAGE) armIndex();
        else if (page == JOG_PAGE) startJog();
        // HOB_STARTS_PAGE is an idle-only parameter page, not a motion mode.
    } else if (key == PLUS || key == MINUS) {
        if (page == GEAR_PAGE) teeth = adjusted(teeth, MIN_TEETH, MAX_TEETH, key);
        else if (page == INDEX_PAGE) parts = adjusted(parts, MIN_PARTS, MAX_PARTS, key);
        else if (page == HOB_STARTS_PAGE) {
            hobStarts = static_cast<uint8_t>(adjusted(hobStarts, MIN_HOB_STARTS, MAX_HOB_STARTS, key));
        } else {
            clockwise = !clockwise;
            digitalWrite(DIR_PIN, clockwise == CW_HIGH ? HIGH : LOW);
        }
    }
    displayDirty = true;
}

void writeRow(uint8_t row, const char *text) {
    char padded[17];
    snprintf(padded, sizeof(padded), "%-16.16s", text);
    if (strcmp(previousRow[row], padded) == 0) return;
    lcd.setCursor(0, row);
    lcd.print(padded);
    memcpy(previousRow[row], padded, sizeof(padded));
}

void render() {
    char first[32], second[32];
    Mode current = mode;
    if (current == FAULT) {
        writeRow(0, "GEAR OVERLOAD");
        writeRow(1, "Select: reset");
        return;
    }
    if (page == GEAR_PAGE) {
        snprintf(first, sizeof(first), "Hob:%s %4luRPM", current == GEAR ? "ARM" : "OFF",
                 static_cast<unsigned long>(spindleRpm > 9999 ? 9999 : spindleRpm));
        snprintf(second, sizeof(second), "Z:%3u K:%u %s", unsigned(teeth), unsigned(hobStarts), clockwise ? "CW" : "CCW");
    } else if (page == INDEX_PAGE) {
        if (indexEndRequested) {
            snprintf(first, sizeof(first), "RELEASE HOLD?");
            snprintf(second, sizeof(second), "SEL:YES LEFT:NO");
        } else if (indexAborted) {
            snprintf(first, sizeof(first), "INDEX ABORTED");
            snprintf(second, sizeof(second), "HOLD SEL:END");
        } else if (!indexSession) {
            snprintf(first, sizeof(first), "INDEX N=%u %s", unsigned(parts), clockwise ? "CW" : "CCW");
            snprintf(second, sizeof(second), "SEL: HOLD ZERO");
        } else {
            // Both rows fit a 16x2 LCD even at 360/360.
            unsigned target = unsigned(indexPosition) + (current == INDEX ? 1u : 0u);
            snprintf(first, sizeof(first), "INDEX %u/%u", target, unsigned(parts));
            snprintf(second, sizeof(second), "%s", current == INDEX ? "MOVING SEL:STOP" :
                     indexPosition == parts ? "DONE SEL:END" : "HOLD SEL:NEXT");
        }
    } else if (page == JOG_PAGE) {
        snprintf(first, sizeof(first), "Jog: %s", current == JOG ? "ON" : "OFF");
        snprintf(second, sizeof(second), "Direction: %s", clockwise ? "CW" : "CCW");
    } else {
        snprintf(first, sizeof(first), "Hob starts: %u", unsigned(hobStarts));
        snprintf(second, sizeof(second), "LEFT - RIGHT +");
    }
    writeRow(0, first);
    writeRow(1, second);
}

void setup() {
    // Preload output latches to avoid selecting the active enable polarity at pinMode.
    digitalWrite(ENABLE_PIN, ENABLE_ACTIVE_HIGH ? LOW : HIGH);
    digitalWrite(STEP_PIN, LOW);
    digitalWrite(DIR_PIN, CW_HIGH ? HIGH : LOW);
    pinMode(ENABLE_PIN, OUTPUT);
    pinMode(STEP_PIN, OUTPUT);
    pinMode(DIR_PIN, OUTPUT);
    pinMode(ENCODER_PIN, INPUT_PULLUP);
    lcd.begin(16, 2);
    initializeTimer();
    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN), encoderTick, RISING);
    lastRpmTime = millis();
    render();
}

void loop() {
    uint32_t now = millis();
    bool completed;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        completed = indexDone;
        indexDone = false;
    }
    if (completed) {
        ++indexPosition;
        // Keep driver enabled at every index, including the final position.
        // Only a confirmed end request releases the driver.
        displayDirty = true;
    }
    if (mode == FAULT) {
        driver(false);
        displayDirty = true;
    }
    if (now - lastRpmTime >= 250u) {
        uint32_t count;
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { count = encoderCount; }
        spindleRpm = motion::rpm(count - lastEncoderCount, now - lastRpmTime, ENCODER_PULSES);
        lastEncoderCount = count;
        lastRpmTime = now;
        if (page == GEAR_PAGE) displayDirty = true;
    }
    Key key = pollKey(now);
    if (key != NONE) onKey(key);
    if (displayDirty && now - lastDisplay >= 50u) {
        render();
        displayDirty = false;
        lastDisplay = now;
    }
}
