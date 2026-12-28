# Signal wiring and commissioning / Подключение

These diagrams show the logical signal connections for the current firmware; the pin blocks do not represent physical header positions. They are not universal electrical schematics. / На схемах указаны логические контакты прошивки, а не физическое расположение разъёмов плат. Choose the interface according to the actual encoder and driver datasheets. Never connect motor power or incompatible signal voltages to Arduino pins.

## System overview / Принцип работы

![System architecture and mechanical transmission](images/system-overview.svg)

## Arduino Mega 2560

The Mega configuration preserves the original 2020 signal pin assignments.

![Arduino Mega 2560 logical wiring diagram](images/wiring-mega2560.svg)

## Arduino Uno R3

This configuration is for the classic AVR Uno R3 (ATmega328P), not Uno R4.

![Arduino Uno R3 logical wiring diagram](images/wiring-uno.svg)

## Pin assignment reference / Таблица контактов

| Signal | Mega 2560 (legacy) | Uno R3 | Function |
|---|---:|---:|---|
| Encoder channel A | D21 | D2 | Rising edges; INPUT_PULLUP |
| STEP | D49 | D3 | Command pulses |
| DIR | D47 | D11 | Rotation direction |
| ENABLE | D45 | D12 | Default active HIGH; configurable |
| Analog keypad | A0 | A0 | Resistor ladder |
| LCD RS / E | D8 / D9 | D8 / D9 | HD44780 |
| LCD D4–D7 | D4–D7 | D4–D7 | 4-bit interface |

LCD D10 is commonly used by the shield backlight; not used by the firmware for motion. Timer1 is reserved by the sketch (do not use conflicting Servo/PWM timer features). The shield's five analog button thresholds may require calibration.

## Electrical interface

- Confirm the encoder output type and compatible logic voltage. Open-collector, push-pull and differential encoders may need different interfaces. This firmware counts only channel A rising edges; channel B/index are not decoded.
- Match the STEP/DIR/ENABLE input voltage, current, polarity and required timing to the driver. The connection of optoisolated input terminals is driver-specific. For non-isolated signals, establish the reference ground as specified by both devices; for isolated drivers follow their interface documentation.
- Use an appropriate separate motor power supply. Keep motor power wiring away from the Arduino and encoder signal conductors.
- ENABLE defaults to active HIGH to retain the original firmware convention; change Config.h if needed. Provide an external hardware mechanism that prevents unintended motion during reset, loss of control or power-up; the Arduino's I/O is not a safety interlock.
- A software fault or stop can disable the driver and therefore remove holding torque. Do not rely on stepper holding torque for safe workholding.
- A qualified machine setup must include appropriate guarding, secure workholding and independent emergency stopping. Do not test new firmware by cutting a part initially.

## Проверка после сборки

Сначала проверить уровни сигналов, направление, полярность ENABLE, частоту и длительность STEP на стенде без обработки. Затем проверить один полный оборот, дробные деления, повторные циклы, медленную синхронизацию, штатную остановку и перегрузку. После любого прерывания заново установить механический ноль. См. [план проверок](VALIDATION.md).
