#pragma once
#include "../ui/color.h"
#include "../hal/controls.h"

namespace effects {

// Convenience alias so subclasses don't need to qualify ui::LedColor.
using LedColor = ui::LedColor;

// Abstract base for all audio effects.
// process() returns the PWM value (0-255) to send to the VCA output.
class Effect {
public:
    virtual uint8_t  process(const hal::Controls& ctrl, uint32_t dt_us) = 0;
    virtual LedColor ledColor() const = 0;
    virtual ~Effect() = default;
};

} // namespace effects
