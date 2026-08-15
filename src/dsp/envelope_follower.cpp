#include "envelope_follower.h"
#include <math.h>

namespace dsp {

void EnvelopeFollower::setTimeConstants(float attackSec, float releaseSec, float sampleRateHz) {
    // One-pole IIR coefficient: coeff = 1 - exp(-1 / (tc * sampleRate))
    attackCoeff_  = 1.0f - expf(-1.0f / (attackSec  * sampleRateHz));
    releaseCoeff_ = 1.0f - expf(-1.0f / (releaseSec * sampleRateHz));
}

float EnvelopeFollower::process(float input) {
    const float absIn = (input < 0.0f) ? -input : input;
    if (absIn > level_) {
        level_ += attackCoeff_  * (absIn - level_);
    } else {
        level_ += releaseCoeff_ * (absIn - level_);
    }
    return level_;
}

} // namespace dsp
