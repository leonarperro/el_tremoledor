#include "tremolo.h"
#include <math.h>

namespace effects {

namespace {
    constexpr float kTwoPi = 6.28318530f;

    // Base LED colours per mode (scaled from original 0..1 floats × 255).
    // Index 0-3 are used by Sine/Triangle/Perc/Square.
    // Index 4 is delegated to PatternRecorder.
    struct ModeColor { uint8_t r, g, b; };
    constexpr ModeColor kModeColors[4] = {
        {204,  26,   0},   // mode 0 – Sine       (0.8, 0.1, 0.0)
        { 26, 230,  13},   // mode 1 – Triangle   (0.1, 0.9, 0.05)
        { 13, 153, 128},   // mode 2 – Percussion (0.05, 0.6, 0.5)
        {204,  51, 179},   // mode 3 – Square     (0.8, 0.2, 0.7)
    };
}

uint8_t Tremolo::process(const hal::Controls& ctrl, uint32_t dt_us) {
    // ── Waveform selection on mode change ─────────────────────────────────────
    if (ctrl.mode != lastMode_) {
        lastMode_ = ctrl.mode;
        switch (ctrl.mode) {
            case 0: waveform_ = &sine_;     break;
            case 1: waveform_ = &triangle_; break;
            case 2: waveform_ = &perc_;     break;
            case 3: waveform_ = &square_;   break;
            default: waveform_ = &sine_;    break;  // mode 4 doesn't use this
        }
    }

    // ── Angle accumulation ────────────────────────────────────────────────────
    const float increment = kTwoPi * ctrl.frequency * (dt_us / 1000000.0f);
    angle_ += increment;
    if (angle_ >= kTwoPi) {
        angle_ -= kTwoPi;
    }

    // ── Mode 4: pattern recorder ──────────────────────────────────────────────
    if (ctrl.mode == 4) {
        const uint8_t patOut = pattern_.process(ctrl, angle_, ctrl.depth, dt_us);
        ledColor_ = pattern_.ledColor();
        return ctrl.button ? patOut : 255u;
    }

    // ── Modes 0-3: standard waveform tremolo ─────────────────────────────────
    const float norm = waveform_->sample(angle_);

    // VCA output: base level (255-depth) modulated up to 255.
    // norm=0 → VCA at (255-depth);  norm=1 → VCA at 255.
    const uint8_t output = static_cast<uint8_t>((255 - ctrl.depth) + norm * ctrl.depth);

    // LED: base colour scaled by normalised waveform level.
    const ModeColor& mc = kModeColors[ctrl.mode < 4 ? ctrl.mode : 0];
    ledColor_ = {
        static_cast<uint8_t>(mc.r * norm),
        static_cast<uint8_t>(mc.g * norm),
        static_cast<uint8_t>(mc.b * norm)
    };

    return ctrl.button ? output : 255u;
}

} // namespace effects
