# Electronic Dividing Head

Arduino-based electronic dividing head for gear hobbing, rotary indexing and manual positioning. A spindle encoder supplies pulses; a STEP/DIR driver turns the workpiece through a mechanical transmission. The controller acts as an electronic gear between the spindle and the workpiece.

**Version 2.0.0-rc.3** — mathematical algorithms and host-side firmware simulations verified. AVR compilation, electrical timing measurements and machine acceptance tests are still required. This is not a safety-rated controller.

[Русская документация](README.ru.md) · [User guide](docs/USER_GUIDE.md) · [Wiring](docs/WIRING.md) · [Algorithms](docs/ALGORITHMS.md) · [Validation](docs/VALIDATION.md) · [Changelog](CHANGELOG.md)

## System architecture

![System architecture of the electronic dividing head](docs/images/system-overview.svg)

Board-specific diagrams: [Arduino Mega 2560](docs/WIRING.md#arduino-mega-2560) · [Arduino Uno R3](docs/WIRING.md#arduino-uno-r3).

## Original hardware, 2020

The project was built and tested on a real dividing head in 2020. The original demonstrations show the physical prototype, not validation of the 2026 firmware.

| Demonstration | Description |
|---|---|
| [Rotary indexing (March 3, 2020)](https://www.youtube.com/watch?v=6Hddix6lLtI) | Arduino, motor driver, stepper and dividing head connected; visual indication of rotation. |
| [Electronic gearing (March 4, 2020)](https://www.youtube.com/watch?v=4xCi7NAoTyo) | Spindle/workpiece synchronization for a 24-tooth gear. |

[YouTube playlist](https://www.youtube.com/playlist?list=PLGU7YpRq7NqgEZV2Ci7KP1BjK_WgH-4Qx) · [Original Chipmaker discussion (Russian)](https://www.chipmaker.ru/topic/230293/)

## Features

- Gear hobbing with an exact integer-ratio pulse accumulator (1–8 hob starts, single-channel encoder; straight-tooth gears).
- Equal-angle indexing (2–360 divisions), exact commanded full-turn closure, maximum quantization error of half a commanded microstep.
- Jogging and selectable workpiece direction; spindle RPM display.
- Nonblocking Timer1 STEP generation, bounded electronic-gear queue, overload fault, mutually exclusive modes and debounced buttons.
- Classic Arduino Uno (ATmega328P) and Mega 2560 board profiles; Mega pin assignments are unchanged from 2020.

## Hardware

- Arduino Uno R3 or Mega 2560, compatible 16×2 LCD Keypad Shield.
- Spindle encoder with compatible logic-level output (one rising-edge channel).
- STEP/DIR/ENABLE motor driver, suitably rated motor and power supply, mechanical dividing head or rotary axis.
- Appropriate electrical interface, mechanical workholding and independent machine stopping arrangements. See [wiring and commissioning notes](docs/WIRING.md).

## Quick start

See the [step-by-step user guide](docs/USER_GUIDE.md) for installing the firmware, configuring the drive, indexing and hobbing. The idle **Hob starts** page selects K = 1–8; the Hob screen displays Z and K.

1. Read the [wiring notes](docs/WIRING.md). Verify the electrical ratings and ENABLE polarity against the actual driver documentation before connecting it.
2. Set the motor steps, microstep switches, integer mechanical reduction, encoder pulses/revolution and driver polarity in [Config.h](dividing_device/Config.h). Defaults are 200 × 8 × 1 = 1,600 commanded pulses per workpiece turn and 500 encoder rising edges per spindle turn.
3. Open [dividing_device.ino](dividing_device/dividing_device.ino) in Arduino IDE; select the classic AVR board, install LiquidCrystal if necessary, compile and upload during safe bench commissioning.
4. Verify timing, polarity and physical motion without cutting, following the [validation checklist](docs/VALIDATION.md).

| LCD Keypad Shield | Function |
|---|---|
| UP / DOWN | Select previous / next page while idle |
| RIGHT / LEFT | Increase / decrease teeth, divisions or hob starts; change direction on Jog page |
| SELECT | Arm/stop Hob; start/stop Jog; hold relative zero, advance one index or abort a moving index; reset a fault |
| SELECT at DONE or ABORTED | Request end of indexing session |
| UP / DOWN during index pause | Request end of session and page change |
| Release confirmation | SELECT releases the driver; LEFT cancels and preserves holding |

The first Select on Index commands ENABLE without a STEP pulse and defines relative zero. The driver remains enabled between index movements (including N/N) and after an aborted index; an aborted position cannot be resumed. A confirmed release, fault, reset or power loss can remove holding torque. Select is a software control, not an emergency stop. Changing direction or mode while moving is disallowed. Re-establish the mechanical origin after abort, fault, reset or power loss.

## Mathematics and tests

The target for position i of N is rounded `i*S/N`, where S is commanded steps per workpiece turn. Its successive differences sum to exactly S. Electronic gearing uses a quotient plus integer remainder to request precisely `floor(k*S*K/(E*Z))` steps after k encoder edges, where E is encoder rising edges per spindle turn Z is the tooth count, and K is the number of hob starts. Actual commanded pulses may lag while the bounded queue drains.

Run native C++11 tests (no Arduino required):

    bash tests/run.sh

Compile both AVR targets with installed Arduino CLI, AVR core and LiquidCrystal:

    arduino-cli core install arduino:avr
    arduino-cli lib install LiquidCrystal
    bash tests/build-arduino.sh

The native tests passed 2,795 indexing cases and 9,540 gearing cases (106,985,100 encoder ticks), including wrap-safe RPM checks and a simulated firmware run for both pin profiles. See [validation](docs/VALIDATION.md) for what these tests do and do not establish.

The original 2020 documentation is preserved [here](docs/README-2020.ru.md) for historical reference; use current instructions instead for v2.

MIT License. Original project © Vladimir Prokhnenko, 2020.
