#pragma once

namespace dsp {

// One-pole IIR peak-follower.
// Attack and release time constants are set independently.
class EnvelopeFollower {
public:
    // Recompute coefficients from time constants and sample rate.
    // attackSec / releaseSec: 63% settling time in seconds.
    void setTimeConstants(float attackSec, float releaseSec, float sampleRateHz);

    // Feed one normalised sample [0, 1]; returns current envelope level [0, 1].
    float process(float input);

    float level() const { return level_; }

private:
    float attackCoeff_  = 0.05f;
    float releaseCoeff_ = 0.005f;
    float level_        = 0.0f;
};

} // namespace dsp
