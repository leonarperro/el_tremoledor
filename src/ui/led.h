#pragma once
#include <stdint.h>
#include "color.h"

namespace ui {

// RGB LED driver.
// Applies quadratic gamma correction and handles the inverted common-anode circuit:
//   analogWrite(pin, 255 - gamma(value))
class RgbLed {
public:
    constexpr RgbLed(uint8_t pinR, uint8_t pinG, uint8_t pinB)
        : pinR_(pinR), pinG_(pinG), pinB_(pinB) {}

    void begin();
    void set(const LedColor& color);
    void off();

private:
    uint8_t pinR_;
    uint8_t pinG_;
    uint8_t pinB_;

    // Quadratic gamma: (v^2) / 255
    static uint8_t gamma(uint8_t v);
};

} // namespace ui
