#pragma once
#include "effect.h"
#include "../dsp/envelope_follower.h"

namespace effects {

// Downward compressor using the guitar envelope read from A3.
//
// Pot mapping in compressor mode:
//   frequency pot (1-25 Hz range) → attack / release speed
//   depth pot (0-255)             → threshold (higher = harder to trigger)
//   mode pot (0-4)                → compression ratio: 1:1, 2:1, 4:1, 6:1, 8:1
class Compressor final : public Effect {
public:
    uint8_t  process(const hal::Controls& ctrl, uint32_t dt_us) override;
    LedColor ledColor() const override { return ledColor_; }

private:
    dsp::EnvelopeFollower follower_;
    float    gain_       = 1.0f;
    float    sampleRate_ = 500.0f;   // estimated loop rate, updated each call
    LedColor ledColor_   = {0, 26, 204};  // default: blue
};

} // namespace effects
