#pragma once
#include <stdint.h>

namespace hal {

struct Controls {
    float   frequency;  // Hz, in [kFreqMin, kFreqMax]
    uint8_t depth;      // 0-255
    uint8_t mode;       // 0-4
    uint8_t envelope;   // 0-255  (guitar envelope from A3)
    bool    button;     // true = pedal active (button held / toggled on)
};

// Sample all pots and the button; returns a fully populated Controls snapshot.
Controls readControls();

// Returns true exactly once when the button has been held for kLongPressDuration_us.
// Must be called every loop with the current button state.
bool checkLongPress(bool buttonState);

} // namespace hal
