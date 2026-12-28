# Changelog

## 2.0.0-rc.1 — 2026-12-28

Release candidate; source and native tests, pending AVR builds and physical validation.

- Exact nearest-position indexing with full-turn closure and ≤0.5 commanded-step quantization error.
- Exact rational gearing via quotient/remainder DDA; no fixed-point drift.
- Hardware Timer1 STEP generation, short encoder ISR, bounded pending-step queue and overload fault.
- Explicit mutually exclusive modes, stoppable moves, debounced Select, parameter/direction locking during motion, configurable staircase acceleration for index/jog.
- Atomically sampled encoder count and elapsed-time RPM calculation; bounded LCD formatting.
- Explicit classic Uno and Mega profiles; legacy Mega pins maintained.
- Compile-time motion configuration checks; configuration moved to Config.h.
- Native C++ tests and host firmware simulations, AVR build script, wiring and validation documents.
- Bilingual READMEs with links to the original 2020 prototype demonstrations and Chipmaker forum.

## 2020 original

Initial standalone Arduino electronic dividing head with gear hobbing, division, direction/jog controls and spindle RPM indication. The original source remains in Git history at commit 50703796e94ad16b2e7c7f351014ec93a2cf8350. The original Russian documentation is preserved in docs/README-2020.ru.md.
