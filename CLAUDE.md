# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Flash

PlatformIO project targeting **Arduino Leonardo (ATmega32U4)**. No `platformio.ini` exists yet; if needed:

```ini
[env:leonardo]
platform = atmelavr
board = leonardo
framework = arduino
```

Common commands:
- `pio run` — build
- `pio run --target upload` — build and flash via USB
- `pio device monitor` — open serial monitor

## Context

Firmware for a **guitar tremolo pedal**. Control is digital (microcontroller reads pots and button, generates waveform), but audio manipulation is analog — the PWM output drives an analog VCA or similar circuit that modulates the guitar signal directly. The microcontroller also receives the **envelope of the input guitar signal** on A3 (`ENV_PIN`), which is used to trigger effects or modulate behavior based on playing dynamics.

## Architecture

Single-file Arduino firmware (`el_tremoledor.ino`, 483 lines) implementing a **tremolo/LFO generator** with PWM output. There is also `el_tremoledor (2).ino`, an earlier/simpler version (no pattern mode, no RGB feedback) kept for reference.

### Pin Map

| Role | Pin |
|---|---|
| Main PWM output (Timer 4, 187.5kHz) | 6 |
| Aux PWM (Timer 4) | 13 |
| Red LED | 9 |
| Green LED | 5 |
| Blue LED | 10 |
| Function button (INPUT_PULLUP) | 7 |
| Frequency pot | A0 |
| Depth pot | A1 |
| Mode selector pot | A2 |
| Envelope/pattern input | A3 |

### Waveform Modes (variable `modo`, driven by A2)

0. Sine
1. Triangle
2. Percussion/Vox (sqrt-shaped sine)
3. Square
4. Pattern — records 2000 samples from A3, replays synced to waveform cycle

### Key Design Points

- **Timer 4 with PLL** runs at 48 MHz, giving 187.5 kHz PWM frequency (ultrasonic, inaudible switching). Configured via direct AVR register writes in `pwm613configure()` — no Arduino `analogWrite()` used for pins 6/13.
- **Loop timing**: `micros()` is measured each iteration and used to compute the phase increment, so frequency stays accurate regardless of loop execution time.
- **Angle** is tracked in milliradians as an integer to avoid float accumulation errors.
- **LED brightness** uses quadratic correction: `(val² / 255)` to linearize perceived luminance.
- **Pattern mode** uses a 4-tap arming sequence on the function button before recording starts.
- Trig constants (`HALF_PI_X1000`, etc.) are pre-computed in `setup()` to avoid runtime `sin()` calls inside the main loop.

### No External Libraries

All timer control is via direct AVR register manipulation (`TCCR4A/B/C/D`, `PLLFRQ`, `OCR4x`, etc.). Reference: https://r6500.blogspot.com/2014/12/fast-pwm-on-arduino-leonardo.html
