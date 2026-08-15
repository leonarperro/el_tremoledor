#include "pwm.h"
#include <avr/io.h>

namespace hal {

void pwmInit(Timer4Freq freq) {
    // Configure Timer 4 for fast PWM, PLL-sourced at 96 MHz / 2 = 48 MHz.
    TCCR4A = 0;
    TCCR4B = static_cast<uint8_t>(freq);
    TCCR4C = 0;
    TCCR4D = 0;

    // Set PLL to 96 MHz, divide by 2 → 48 MHz Timer 4 clock.
    PLLFRQ = (PLLFRQ & 0xCF) | 0x30;

    // TOP = 255 → 8-bit resolution.
    OCR4C = 255;
}

void pwmWrite6(uint8_t value) {
    OCR4D   = value;
    DDRD   |= (1 << 7);   // pin 6 on Leonardo is PD7
    TCCR4C |= 0x09;       // enable OC4D output, non-inverting
}

void pwmWrite13(uint8_t value) {
    OCR4A   = value;
    DDRC   |= (1 << 7);   // pin 13 on Leonardo is PC7
    TCCR4A  = 0x82;       // enable OC4A output, non-inverting
}

} // namespace hal
