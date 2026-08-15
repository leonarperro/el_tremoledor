#include "config.h"
#include "hal/pwm.h"
#include "hal/controls.h"
#include "effects/tremolo.h"
#include "effects/compressor.h"
#include "ui/led.h"
#include <Arduino.h>

// Static (no heap) instances of all top-level objects.
static effects::Tremolo    tremolo;
static effects::Compressor compressor;
static effects::Effect*    activeEffect = &tremolo;
static ui::RgbLed          led(kPinLedR, kPinLedG, kPinLedB);
static uint32_t            lastLoopUs   = 0;

void setup() {
    hal::pwmInit();

    // Start with VCA fully open (255 = max passthrough) and aux off.
    hal::pwmWrite6(255);
    hal::pwmWrite13(0);

    pinMode(kPinButton, INPUT_PULLUP);
    led.begin();

    lastLoopUs = micros();
}

void loop() {
    const uint32_t now   = micros();
    const uint32_t dt_us = now - lastLoopUs;
    lastLoopUs = now;

    const hal::Controls ctrl = hal::readControls();

    // Long-press (1.5 s) toggles between tremolo and compressor.
    if (hal::checkLongPress(ctrl.button)) {
        activeEffect = (activeEffect == static_cast<effects::Effect*>(&tremolo))
                     ? static_cast<effects::Effect*>(&compressor)
                     : static_cast<effects::Effect*>(&tremolo);
    }

    const uint8_t      pwm   = activeEffect->process(ctrl, dt_us);
    const ui::LedColor color = activeEffect->ledColor();

    hal::pwmWrite6(pwm);
    led.set(color);
}
