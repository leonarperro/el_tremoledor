#include "led.h"
#include <Arduino.h>

namespace ui {

uint8_t RgbLed::gamma(uint8_t v) {
    return static_cast<uint8_t>((uint16_t(v) * v) / 255u);
}

void RgbLed::begin() {
    pinMode(pinR_, OUTPUT);
    pinMode(pinG_, OUTPUT);
    pinMode(pinB_, OUTPUT);
    off();
}

void RgbLed::set(const LedColor& color) {
    // Inverted circuit: 255 = off, 0 = full brightness.
    analogWrite(pinR_, 255 - gamma(color.r));
    analogWrite(pinG_, 255 - gamma(color.g));
    analogWrite(pinB_, 255 - gamma(color.b));
}

void RgbLed::off() {
    analogWrite(pinR_, 255);
    analogWrite(pinG_, 255);
    analogWrite(pinB_, 255);
}

} // namespace ui
