#include "waveform.h"
#include <math.h>

namespace dsp {

namespace {
    constexpr float kPi     = 3.14159265f;
    constexpr float kTwoPi  = 6.28318530f;
    constexpr float kHalfPi = 1.57079632f;
    constexpr float k3Pi2   = 4.71238898f;
}

// ── SineWave ─────────────────────────────────────────────────────────────────
// Normalised to [0, 1]: 0 at angle=0, peak 1 at π/2, back to 0 at π,
// trough 0 at 3π/2 would be negative — but we shift up:
//   (sin(angle) + 1) / 2
float SineWave::sample(float angle) const {
    return (sinf(angle) + 1.0f) * 0.5f;
}

// ── TriangleWave ──────────────────────────────────────────────────────────────
// Replicates original map()-based logic, returning normalised [0, 1].
// Quadrant layout (peaks at π/2):
//   Q1 [0,      π/2):  0.5 → 1.0
//   Q2 [π/2,    π):    1.0 → 0.5
//   Q3 [π,    3π/2):   0.5 → 0.0
//   Q4 [3π/2,  2π):    0.0 → 0.5
float TriangleWave::sample(float angle) const {
    // t is the fractional progress within the current quadrant [0, 1)
    if (angle < kHalfPi) {
        const float t = angle / kHalfPi;
        return 0.5f + t * 0.5f;
    } else if (angle < kPi) {
        const float t = (angle - kHalfPi) / kHalfPi;
        return 1.0f - t * 0.5f;
    } else if (angle < k3Pi2) {
        const float t = (angle - kPi) / kHalfPi;
        return 0.5f - t * 0.5f;
    } else {
        const float t = (angle - k3Pi2) / kHalfPi;
        return t * 0.5f;
    }
}

// ── PercWave ──────────────────────────────────────────────────────────────────
// Percussion-style transient: bright attack, fast decay.
// Original: (sin(sqrt(angle * π * 1.15)) + 1) / 2
float PercWave::sample(float angle) const {
    return (sinf(sqrtf(angle * kPi * 1.15f)) + 1.0f) * 0.5f;
}

// ── SquareWave ────────────────────────────────────────────────────────────────
float SquareWave::sample(float angle) const {
    return angle < kPi ? 1.0f : 0.0f;
}

} // namespace dsp
