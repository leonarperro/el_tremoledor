#pragma once
#include <stdint.h>

namespace hal {

enum class Timer4Freq : uint8_t {
    kHz187 = 1,
    kHz94  = 2,
    kHz47  = 3,
    kHz23  = 4,
    kHz12  = 5,
    kHz6   = 6,
    kHz3   = 7
};

// Initialise Timer 4 for high-frequency PWM on pins 6 and 13.
void pwmInit(Timer4Freq freq = Timer4Freq::kHz187);

// Write an 8-bit value to PWM pin 6 (OCR4D).
void pwmWrite6(uint8_t value);

// Write an 8-bit value to PWM pin 13 (OCR4A).
void pwmWrite13(uint8_t value);

} // namespace hal
