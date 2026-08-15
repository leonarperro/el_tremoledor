#include "compressor.h"
#include <Arduino.h>
#include <math.h>

namespace effects {

namespace {
    // Compression ratios indexed by ctrl.mode (0-4).
    constexpr float kRatios[5] = {1.0f, 2.0f, 4.0f, 6.0f, 8.0f};

    // Attack range:   1 ms .. 200 ms
    // Release range: 10 ms .. 2000 ms
    constexpr float kAttackMin_s  = 0.001f;
    constexpr float kAttackMax_s  = 0.200f;
    constexpr float kRelMin_s     = 0.010f;
    constexpr float kRelMax_s     = 2.000f;

    // Gain smoothing: simple one-pole with fixed fast/slow coefficient.
    constexpr float kGainAttack  = 0.10f;
    constexpr float kGainRelease = 0.01f;
}

uint8_t Compressor::process(const hal::Controls& ctrl, uint32_t dt_us) {
    // ── Update estimated sample rate ──────────────────────────────────────────
    if (dt_us > 0) {
        sampleRate_ = 1000000.0f / static_cast<float>(dt_us);
    }

    // ── Map frequency pot (1-25) → normalised speed 0..1 ─────────────────────
    constexpr float kFreqMin = 1.0f;
    constexpr float kFreqMax = 25.0f;
    const float normSpeed = (ctrl.frequency - kFreqMin) / (kFreqMax - kFreqMin);

    const float attackSec  = kAttackMin_s  + normSpeed * (kAttackMax_s - kAttackMin_s);
    const float releaseSec = kRelMin_s     + normSpeed * (kRelMax_s    - kRelMin_s);

    follower_.setTimeConstants(attackSec, releaseSec, sampleRate_);

    // ── Envelope detection ────────────────────────────────────────────────────
    const float envNorm = ctrl.envelope / 255.0f;
    const float level   = follower_.process(envNorm);

    // ── Gain computation ──────────────────────────────────────────────────────
    const float threshold = ctrl.depth / 255.0f;
    const uint8_t modeIdx = ctrl.mode < 5 ? ctrl.mode : 4;
    const float ratio     = kRatios[modeIdx];

    float targetGain = 1.0f;
    if (level > threshold) {
        const float reduction = (level - threshold) * (1.0f - 1.0f / ratio);
        targetGain = 1.0f - reduction;
        if (targetGain < 0.0f) targetGain = 0.0f;
    }

    // Smooth gain changes (different rates for attack/release of gain).
    const float gainCoeff = (targetGain < gain_) ? kGainAttack : kGainRelease;
    gain_ += gainCoeff * (targetGain - gain_);

    // ── LED: blue (unity gain) → red (maximum compression) ───────────────────
    const uint8_t redAmount  = static_cast<uint8_t>((1.0f - gain_) * 255.0f);
    const uint8_t blueAmount = static_cast<uint8_t>(gain_ * 255.0f);
    ledColor_ = {redAmount, 0, blueAmount};

    // ── Output ────────────────────────────────────────────────────────────────
    // Gain is applied as a VCA control value (0-255).
    const uint8_t out = static_cast<uint8_t>(gain_ * 255.0f);
    return ctrl.button ? out : 255u;
}

} // namespace effects
