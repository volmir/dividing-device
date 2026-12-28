# Integer motion mathematics

The mathematical core (MotionMath.h) does not depend on Arduino.

## Equal-angle indexing

Let S be the number of commanded pulses per workpiece revolution, N the number of parts, and i the index number (0 ≤ i ≤ N).

- `P(i) = floor((i*S + floor(N/2))/N)`
- `Δ(i) = P(i+1) − P(i)`

The sum telescopes: `P(N) − P(0) = S`. Every position differs from its ideal by at most 1/2 pulse; every interval is floor(S/N) or ceil(S/N). The implementation uses uint64_t for the intermediate product. For S = 1600, N = 17, the sum is exactly 1600, not 1599.

The old 2020 algorithm truncated the remainder to hundredths and placed the longer intervals first. Numerical comparisons across N = 2…360:

| S | Old non-closing cases | Old maximum absolute position error | v2 maximum bound |
|---:|---:|---:|---:|
| 1600 | 338/359 | 19.938° | 0.1125° |
| 4800 | 323/359 | 6.608° | 0.0375° |
| 64000 | 338/359 | 0.477° | 0.002813° |

All three v2 sets close exactly. These are digital quantization values, not measured machine accuracy.

## Electronic gear (single-start hob)

For a spindle encoder yielding E rising edges per turn and a gear with Z teeth, the workpiece must receive S steps every `E*Z` encoder edges.

Set `D = E*Z`, `Q = floor(S/D)`, `R = S mod D`. Initialize phase = 0. Each incoming edge requests Q steps, adds R to phase, and requests one additional step if phase crosses D, subtracting D.

After k edges, the total requested steps are `floor(k*S/D)` and phase is `(k*S) mod D`. This follows by induction from the quotient/remainder identity. The implementation uses a comparison against D−R to avoid overflow. No fixed-point approximation is needed; ratios above and below 1 are supported subject to output capacity.

One full workpiece turn corresponds to D edges and S requested pulses. The target differs from the ideal by less than one pulse. Requested pulses are not necessarily already emitted: Timer1 drains a bounded queue. If the queue would exceed its limit, the controller enters a fault state rather than silently discarding requested pulses and continuing. Reset starts a new relative phase; it does not restore mechanical position.

There is no feedback from the workpiece, absolute homing, quadrature decoding or reversal tracking. Real spindle encoder loss, signal noise, backlash, stepper stalls, unknown driver behavior, physical microstep nonlinearity and load all invalidate any inference of exact physical angle.

## Timing

Timer1 nominal tick = 100 µs. A gear pulse needs a high tick and at least a low tick: nominal ceiling 5,000 commanded pulses/s. For a spindle speed n RPM, requested step rate = `n*S/(60*Z)`, and encoder input rate = `n*E/60`.

Index/jog nominal start rate is 500 pulses/s and maximum 2,000 pulses/s, with a conservative configurable staircase ramp. The rates are design parameters, not measured sustainable limits. Real-time interrupt latency, mechanical torque and the specific driver must be measured and margins established. See [validation](VALIDATION.md).
