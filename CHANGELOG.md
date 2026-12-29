# Changelog

## 2.0.0-rc.3 — 2026-12-29

- Index starts by enabling the driver at relative zero without issuing STEP pulses; Select then advances one division at a time.
- LCD identifies HOLD, MOVING, DONE and ABORTED with contextual key hints and a dedicated release confirmation screen.
- Navigating away or ending at N/N requires explicit confirmation before dropping ENABLE; LEFT cancels. An interrupted index stops new pulses, preserves the enable command and invalidates the position until the session ends.
- Expanded host firmware tests for zero arming, exact completed pulse count, screen states, abort, cancelled and confirmed release on both board profiles; updated user guides. AVR and hardware validation remain pending.

## 2.0.0-rc.2 — 2026-12-29

- Select 1–8 hob starts from an idle-only Hob starts menu page; default remains K=1. The Hob screen shows Z, K, commanded direction and spindle RPM; ARM denotes synchronization armed, not measured workpiece motion.
- Exact multi-start electronic gear: K/Z workpiece/hob ratio, 64-bit setup numerator, unchanged bounded ISR accumulator.
- Expanded native tests to 9,540 ratios and 106,985,100 encoder edges; tested multi-start operation in both host firmware profiles.
- Bilingual user guide covering first-time installation, commissioning, indexing and straight-tooth hobbing; links to photographs of the tool and industrial process.
- Helical gear generation and additional feed-axis synchronization remain outside scope. AVR compilation and hardware validation remain pending.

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
