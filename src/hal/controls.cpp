#include "controls.h"
#include "../config.h"
#include <Arduino.h>

namespace hal {

// ── Internal helpers ─────────────────────────────────────────────────────────

static uint8_t mapMode(uint16_t raw) {
    if (raw <= 205)  return 0;
    if (raw <= 410)  return 1;
    if (raw <= 615)  return 2;
    if (raw <= 820)  return 3;
    return 4;
}

// ── Public API ────────────────────────────────────────────────────────────────

Controls readControls() {
    Controls c;

    // Frequency: pot raw 0-1023 → kFreqMin..kFreqMax Hz
    const uint16_t freqRaw = static_cast<uint16_t>(analogRead(kPinFreq));
    c.frequency = kFreqMin + (kFreqMax - kFreqMin) * (freqRaw / 1023.0f);

    // Depth: 0-1023 → 0-255
    const uint16_t depthRaw = static_cast<uint16_t>(analogRead(kPinDepth));
    c.depth = static_cast<uint8_t>(depthRaw >> 2);

    // Mode: pot raw → 0-4
    const uint16_t modeRaw = static_cast<uint16_t>(analogRead(kPinMode));
    c.mode = mapMode(modeRaw);

    // Envelope: 0-1023 → 0-255
    const uint16_t envRaw = static_cast<uint16_t>(analogRead(kPinEnvelope));
    c.envelope = static_cast<uint8_t>(envRaw >> 2);

    // Button: INPUT_PULLUP, active LOW → invert so true = pressed
    c.button = (digitalRead(kPinButton) == LOW);

    return c;
}

bool checkLongPress(bool buttonState) {
    static bool     pressActive_   = false;
    static bool     firedThisPress_ = false;
    static uint32_t pressStart_us_ = 0;

    if (buttonState) {
        if (!pressActive_) {
            // Fresh press: start timer.
            pressActive_    = true;
            firedThisPress_ = false;
            pressStart_us_  = micros();
        } else if (!firedThisPress_) {
            const uint32_t held = micros() - pressStart_us_;
            if (held >= kLongPressDuration_us) {
                firedThisPress_ = true;
                return true;
            }
        }
    } else {
        pressActive_    = false;
        firedThisPress_ = false;
    }

    return false;
}

} // namespace hal
