# User guide

Version 2.0.0-rc.3 · [Русский](USER_GUIDE.ru.md) · [Wiring](WIRING.md) · [Validation](VALIDATION.md)

The controller supports two primary modes: discrete equal-angle indexing and continuous electronic gearing for hobbing straight-tooth gears. Jog is an auxiliary positioning mode.

**Status:** host-side software tests have passed, but this revision has not been validated on actual machinery. The [2020 prototype videos](https://www.youtube.com/playlist?list=PLGU7YpRq7NqgEZV2Ci7KP1BjK_WgH-4Qx) do not validate the updated firmware. Select is a software command, not an independent machine emergency stop.

## 1. Required equipment

| Component | Purpose |
|---|---|
| Classic Arduino Uno R3 or Mega 2560 | Controller |
| 16×2 LCD Keypad Shield | Display and keys |
| Stepper motor, STEP/DIR driver, rated power supply | Workpiece rotation |
| Dividing head, transmission and workholding fixture | Positioning and workholding |
| Spindle encoder | Hobbing synchronization; optional for indexing |
| Gear hob | Generating straight-tooth gears |
| Independent guarding and machine stopping provisions | Safe operation |

The mechanical assembly must provide the necessary rigidity, accuracy, torque and secure workholding. The controller does not operate the hob spindle, depth of cut or axial feed.

## 2. Installation and configuration

1. Download the project ([source ZIP](https://github.com/volmir/dividing-device/archive/refs/heads/master.zip)) and extract it.
2. Connect signals according to the [board-specific maps](WIRING.md) and the driver/encoder datasheets. Verify interface levels, supply arrangements, ENABLE polarity and safe reset behavior. Do not connect motor power to Arduino pins.
3. Open dividing_device/dividing_device.ino in Arduino IDE. Select the classic AVR Uno or Mega 2560, the appropriate port and the LiquidCrystal library.
4. Open dividing_device/Config.h and match the actual hardware parameters.
5. Compile and upload. Perform the [bench validation](VALIDATION.md) without cutting: direction, one full turn, indexing, signals, holding and stopping.

| Config.h setting | Meaning |
|---|---|
| MOTOR_FULL_STEPS | Motor full steps per motor revolution |
| MICROSTEPS | Driver subdivision (for example 4 for 1/4); match driver switches |
| REDUCTION | Motor revolutions per workpiece revolution; currently an integer |
| ENCODER_PULSES | Channel A rising edges actually counted per hob revolution |
| ENABLE_ACTIVE_HIGH / CW_HIGH | Driver enable and direction polarities |
| DEFAULT_HOB_STARTS | Initial hob starts at power-up, 1–8 |
| START_PERIOD / FAST_PERIOD | Initial and maximum Index/Jog step periods in timer ticks |

Commanded pulses per workpiece revolution: S = MOTOR_FULL_STEPS × MICROSTEPS × REDUCTION. The current revision requires S ≥ 360. More pulses demand higher STEP frequency; fewer pulses increase quantization error. Microstep resolution does not establish physical accuracy.

ENCODER_PULSES is not necessarily the encoder's quadrature ×4 count: only channel A rising edges are used. Account for any encoder-to-hob transmission.

**Example:** 200 full steps, 1/4 microstepping, 6:1 motor-to-workpiece reduction, 500 encoder edges per hob revolution. S = 200 × 4 × 6 = 4800. This illustrates the calculation, not machine-specific recommendations.

## 3. Menu

| Page | LEFT / RIGHT | SELECT |
|---|---|---|
| Hob | Teeth Z (6–360) | Arm / stop synchronization |
| Index | Set N (2–360) before arming | Hold relative zero; next index; abort motion; request end at DONE or ABORTED |
| Jog | Toggle CW/CCW with either key | Start / stop rotation |
| Hob starts | Hob starts K (1–8) | No motion |

UP/DOWN change pages while idle. During an Index session, they request confirmation before releasing the driver or leaving the page. Select confirms release, LEFT cancels the request. Parameters are locked during active sessions; Select aborts motion. Reset loses position and menu settings; K defaults to DEFAULT_HOB_STARTS.

## 4. Equal-angle indexing (Index)

Use for equal angular positions, circumferential holes, polygons or gear cutting with a disc form cutter.

1. Secure the workpiece, establish the initial position and choose the direction on Jog.
2. Select Index and set N; e.g., N = 24 gives 15° spacing.
3. With the spindle stopped and the tool safely clear, press Select at SEL: HOLD ZERO. The controller commands ENABLE and defines the current position as relative zero (0/N), without sending any STEP pulse. Verify the actual position after energizing; a motor may settle mechanically when current is applied.
4. For cutting, use a mechanical axis lock adequate for the cutting loads. Stepper holding torque is supplementary and not a guaranteed mechanical lock. The initial position 0/N can be machined.
5. After machining, withdraw the tool, stop the spindle, safely release the axis lock and press Select for the next index. Wait for HOLD and verify position before machining. Repeat as needed.
6. At N/N the screen displays DONE and the driver stays enabled. N is the original zero; if already machined, do not machine it again. With the axis safely secured, press Select to request release, then Select again to confirm (LEFT cancels).

### Index display and controls

| Display (example N=24) | Meaning / action |
|---|---|
| INDEX N=24 CW / SEL: HOLD ZERO | Select commands hold at relative zero without a STEP pulse |
| INDEX 0/24 / HOLD SEL:NEXT | Hold commanded; Select advances one index |
| INDEX 1/24 / MOVING SEL:STOP | Moving toward target 1; Select aborts |
| INDEX 24/24 / DONE SEL:END | Full turn completed; hold remains commanded |
| INDEX ABORTED / HOLD SEL:END | Motion interrupted, position invalid; no further indexing until session ends |
| RELEASE HOLD? / SEL:YES LEFT:NO | Select releases the driver; LEFT cancels and continues holding |

UP/DOWN while holding requests release and a page change; the page stays unchanged until confirmation. During motion, Select stops new STEP pulses and retains ENABLE, but invalidates the logical position; the last active pulse is completed. Abort does not guarantee a physically safe stop: use independent machine stopping arrangements. Do not resume a canceled movement. After confirmed release, interruption, reset, fault or loss of supply, verify and re-establish the mechanical origin as necessary. HOLD only indicates the enable command, not measured shaft position or holding torque.

The positions distribute whole pulses evenly. The commanded sum over a full turn is S, with at most half a commanded microstep of position quantization error. Backlash, compliance, microstep nonlinearity and missed steps are not compensated.

## 5. Gear hobbing (Hob)

The firmware supplies electronic gearing between the hob spindle and workpiece for straight-tooth gears.

A hob has helical cutting threads; it is not a disc form cutter. For a spur gear, mechanically tilt the hob axis from the perpendicular-axis arrangement by its lead angle, choosing the correct sign for hob hand and mounting. Follow the actual tool marking and supplier instructions. K is the number of independent helical starts, not the number of flutes or gashes.

- [Gear hob photograph](https://commons.wikimedia.org/wiki/File:Gear-hob.jpg) — Dirk Gräfe, CC BY-SA 3.0.
- [Hob beside a finished gear](https://commons.wikimedia.org/wiki/File:W%C3%A4lzfr%C3%A4ser_und_gefr%C3%A4ste_Verzahnung.JPG) — Dirk Gräfe, CC BY-SA 3.0.
- [Industrial multi-start hobs](https://www.yashtools.com/multi-start-gear-hob-cutters.php) — manufacturer's catalogue; the photo does not establish an exact start count.
- [Original 24-tooth prototype test](https://www.youtube.com/watch?v=4xCi7NAoTyo).

### Rotation ratio

Workpiece RPM / hob RPM = K / Z.

For Z = 24:

| Hob starts K | Hob revolutions per workpiece revolution | Workpiece RPM at hob 120 RPM |
|---:|---:|---:|
| 1 | 24 | 5 |
| 2 | 12 | 10 |
| 3 | 8 | 15 |

Required STEP rate = hob RPM × S × K / (60 × Z). Example: S = 4800, Z = 24, K = 2 and hob 120 RPM gives 800 pulses/s. This is a calculation, not an approved cutting condition. The nominal software ceiling in Hob is 5000 pulses/s; measure sustainable input/output rates and margins for the assembled machine.

### Workflow

1. Select the correct hob for the module, tooth profile and tooth count. Verify the number of starts, thread hand and mounting angle; secure the hob and workpiece.
2. Set K on Hob starts and the workpiece rotation direction on Jog. Set actual Z on Hob; do not enter Z/K.
3. With the spindle stopped and the tool clear, press Select on Hob. ARM means synchronization is armed, not that physical workpiece motion is verified.
4. Verify the ratio, rotation direction and encoder capture on a safe bench setup. Plan axial feed and depth independently of this controller.
5. After successful hardware checks, follow the machine and tool's approved process. Do not mechanically lock the rotating axis during continuous hobbing; securely clamp the workpiece to the rotating fixture.
6. For normal completion withdraw the tool and stop the spindle while maintaining synchronization; then stop Hob. Use independent machine stopping arrangements in an emergency.

The encoder is required for this implementation of synchronization. Do not reverse the spindle during hobbing: single-channel sensing cannot identify direction. GEAR OVERLOAD, stalls, reset or power failure may invalidate phase alignment. Do not resume cutting without checking and restoring the setup.

Helical gear generation with differential axial-feed compensation and workpiece position feedback are not implemented. Other machine axes, tooling and cutting conditions are outside the controller's scope.

## 6. Holding and commissioning

After indexing the driver remains under an ENABLE command. Actual holding torque depends on the driver, idle current, motor, transmission and applied load. Neither STEP count nor ENABLE proves workpiece position or safe holding. Use a properly rated mechanical axis lock for discrete machining if stiffness and safety are not otherwise demonstrated. Do not rely on the motor as a safety brake.

Before machining, complete the [hardware validation checklist](VALIDATION.md). Set current, speed and acceleration according to component data and measured safe bench behavior.
