# Validation and release status

Firmware candidate: 2.0.0-rc.3. Original demonstrations are from March 2020. The following results refer to the 2026 rewrite unless otherwise noted.

## Reproducible host checks

Run bash tests/run.sh with a standard C++11 compiler. The test scripts use temporary binaries and require no GitHub Actions.

| Check | Result |
|---|---|
| Exact closure, nearest-step error bound, adjacent interval length | PASS — 2,795 parameter cases, including all 2–360 parts for five resolutions and random cases |
| Integer electronic gearing, exact quotient and remainder | PASS — 9,540 ratio cases; 106,985,100 input edges; K = 1–8 |
| RPM, non-nominal sampling interval and counter rollover | PASS |
| Firmware host simulation (UNO pin profile) | PASS |
| Firmware host simulation (MEGA2560 pin profile) | PASS |
| Actual AVR compilation with Arduino core and LiquidCrystal | NOT RUN — Arduino CLI and AVR compiler unavailable in audit environment |
| Measured pulse widths, frequency, encoder capture rate, overload | NOT RUN |
| Physical positional accuracy, hobbing, torque, acceleration | NOT RUN |

The firmware simulation uses Arduino/AVR stubs, manual timer callbacks, a virtual pin array and a virtual keypad. It checks pulse counts, mode locking, indexing, zero arming without STEP commands, LCD states including 360/360, explicit release confirmation/cancellation, abort with hold and invalidated position, jogging, overload detection, no Select auto-repeat, K selection and a complete three-start gearing test on both pin profiles. It is not AVR emulation and does not model real interrupt jitter or concurrent execution. No measured hardware performance is claimed.

## AVR builds

Install Arduino CLI, arduino:avr core and LiquidCrystal library, then run bash tests/build-arduino.sh. Verify warnings and SRAM/flash usage for both boards.

## Hardware acceptance checklist (before use)

Use a safely isolated bench setup without cutting or an exposed rotating tool. Verify driver and encoder ratings and independent stop arrangements.

- [ ] Verify reset/power-up/disabled states and both driver polarities as configured.
- [ ] Measure STEP high/low widths, DIR setup/hold and ENABLE timing with a logic analyzer.
- [ ] Sweep encoder input rates from low speed with a known test pulse source; compare exact input/output counts, including intervals with LCD activity and button operations.
- [ ] Measure maximum sustainable encoder and step rates for the actual board; report margins and firmware revision.
- [ ] Verify overload causes no further STEP rising edges, driver stops as designed, and reset requires a new origin.
- [ ] Verify single- and multi-start synchronization with the actual hob, correct physical rotation direction and mechanical setup, without cutting first.
- [ ] Verify every mode and stop action, including zero arming, pause/hold at N/N, explicit release confirmation/cancellation, abort with commanded hold, reset and power interruption.
- [ ] Measure index closure and positional error independently with suitable metrology.
- [ ] Evaluate acceleration and torque margins at the chosen microstep/reduction settings without load, then under professionally controlled conditions.
- [ ] Validate a controlled manufacturing process with calibrated measurements only after the above tests pass.

No software test establishes machine safety, mechanical position or freedom from lost steps; the output is open-loop. Do not use the development candidate for unattended or safety-critical machining.
