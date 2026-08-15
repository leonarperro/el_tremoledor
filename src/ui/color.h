#pragma once
#include <stdint.h>

namespace ui {

struct LedColor {
    uint8_t r, g, b;

    static constexpr LedColor off()   { return {0,   0,   0};   }
    static constexpr LedColor white() { return {255, 255, 255}; }
};

} // namespace ui
