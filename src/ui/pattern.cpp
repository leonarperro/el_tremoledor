#include "pattern.h"
#include <Arduino.h>
#include <math.h>

namespace ui {

namespace {
    constexpr float kTwoPi = 6.28318530f;

    // Catmull-Rom spline evaluation between p1 and p2 (p0, p3 are tangent guides).
    // t in [0, 1]. Returns value potentially slightly outside [p1, p2] at cusps.
    static float catmullRom(float p0, float p1, float p2, float p3, float t) {
        const float t2 = t * t;
        const float t3 = t2 * t;
        return 0.5f * (
              2.0f * p1
            + (-p0 + p2) * t
            + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2
            + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3
        );
    }

    // Blink parameters
    constexpr uint32_t kBlinkPeriod_ms = 700U;
    constexpr uint32_t kBlinkOn_ms     = 50U;

    // LED colours (linear 0-255 before gamma, which is applied by RgbLed::set)
    constexpr LedColor kColorArmed     = {255,   0,   0};  // red
    constexpr LedColor kColorRecording = {255,   0,   0};  // red solid
    constexpr LedColor kColorPlaying   = {255, 255, 255};  // white
    constexpr LedColor kColorHasRec    = {  0, 255,   0};  // green  (blink)
    constexpr LedColor kColorEmpty     = {179, 179,   0};  // yellow (blink)
}

// ── Blink helper ─────────────────────────────────────────────────────────────

static LedColor blinkColor(const LedColor& color) {
    const uint32_t phase = millis() % kBlinkPeriod_ms;
    return (phase < kBlinkOn_ms) ? color : LedColor::off();
}

// ── LED update ────────────────────────────────────────────────────────────────

void PatternRecorder::updateLed() {
    switch (state_) {
        case State::Armed:
            ledColor_ = blinkColor(kColorArmed);
            break;
        case State::Recording:
            ledColor_ = kColorRecording;
            break;
        case State::Playing:
            ledColor_ = kColorPlaying;
            break;
        case State::Idle:
            ledColor_ = hasRec_ ? blinkColor(kColorHasRec)
                                 : blinkColor(kColorEmpty);
            break;
    }
}

// ── Button event handlers ─────────────────────────────────────────────────────

void PatternRecorder::onPress(const hal::Controls& /*ctrl*/) {
    switch (state_) {
        case State::Idle: {
            const uint32_t now = millis();
            if (tapCount_ == 0 || (now - lastEdgeMs_) > kArmingWindow_ms) {
                // Outside window or first tap — restart counter.
                tapCount_ = 1;
            } else {
                ++tapCount_;
            }
            lastEdgeMs_ = now;

            if (tapCount_ >= kArmingTapCount) {
                tapCount_ = 0;
                state_    = State::Armed;
            } else if (hasRec_ && tapCount_ == 1) {
                // Single tap with an existing recording → replay.
                // (Only triggers on the first tap of a fresh sequence.)
                // We do this lazily: keep counting, but if user doesn't
                // reach 4 taps within the window and has a recording, start playing.
                // Actual transition happens in onRelease if still Idle+hasRec.
            }
            break;
        }

        case State::Armed:
            // Start recording: reset buffer.
            sampleCount_ = 0;
            recordAccum_ = 0;
            state_       = State::Recording;
            break;

        case State::Recording:
            // Button press while recording is treated as release (handled in onRelease).
            break;

        case State::Playing:
            // Stop playback.
            state_    = State::Idle;
            tapCount_ = 0;
            break;
    }
}

void PatternRecorder::onRelease() {
    switch (state_) {
        case State::Recording:
            if (sampleCount_ > 0) {
                state_ = State::Playing;
                hasRec_ = true;
            } else {
                state_ = State::Idle;
            }
            break;

        case State::Idle:
            // Check if tap timer expired and we have a recording → play.
            if (hasRec_ && tapCount_ > 0) {
                const uint32_t elapsed = millis() - lastEdgeMs_;
                if (elapsed > kArmingWindow_ms) {
                    // Taps didn't reach arm threshold; single-tap play.
                    state_    = State::Playing;
                    tapCount_ = 0;
                }
            }
            break;

        default:
            break;
    }
}

// ── Main process ──────────────────────────────────────────────────────────────

uint8_t PatternRecorder::process(const hal::Controls& ctrl, float angle, uint8_t depth, uint32_t dt_us) {
    const bool btn = ctrl.button;

    // Edge detection.
    if (btn && !lastBtn_) {
        onPress(ctrl);
    } else if (!btn && lastBtn_) {
        onRelease();
    }
    lastBtn_ = btn;

    // Check for Idle→Play transition after arming window expires.
    if (state_ == State::Idle && hasRec_ && tapCount_ > 0) {
        const uint32_t elapsed = millis() - lastEdgeMs_;
        if (elapsed > kArmingWindow_ms) {
            // Taps didn't reach 4 → if button not being held, play.
            if (!btn) {
                state_    = State::Playing;
                tapCount_ = 0;
            }
        }
    }

    updateLed();

    uint8_t output = 255;  // default: bypass

    switch (state_) {
        case State::Recording: {
            // Time-gated sampling: store one point every kPatternSampleInterval_us.
            recordAccum_ += dt_us;
            if (recordAccum_ >= kPatternSampleInterval_us) {
                recordAccum_ -= kPatternSampleInterval_us;  // subtract to preserve timing debt
                if (sampleCount_ < kPatternCapacity) {
                    samples_[sampleCount_++] = ctrl.envelope;
                } else {
                    // Buffer full → automatically switch to Playing.
                    hasRec_ = true;
                    state_  = State::Playing;
                }
            }
            // Pass envelope through so user can monitor the guitar signal.
            output = ctrl.envelope;
            break;
        }

        case State::Playing: {
            if (sampleCount_ == 1) {
                const uint8_t base = 255 - depth;
                output = static_cast<uint8_t>(base + (samples_[0] / 255.0f) * depth);
            } else if (sampleCount_ > 1) {
                // Catmull-Rom interpolation across N-1 segments.
                const float ci = (angle / kTwoPi) * static_cast<float>(sampleCount_ - 1);
                const uint16_t seg = static_cast<uint16_t>(ci);
                const uint16_t s   = (seg < sampleCount_ - 1u) ? seg : sampleCount_ - 2u;
                const float    t   = ci - static_cast<float>(s);

                const float p1 = static_cast<float>(samples_[s]);
                const float p2 = static_cast<float>(samples_[s + 1]);
                const float p0 = (s > 0)                  ? static_cast<float>(samples_[s - 1]) : p1;
                const float p3 = (s + 2u < sampleCount_)  ? static_cast<float>(samples_[s + 2]) : p2;

                float interp = catmullRom(p0, p1, p2, p3, t);
                if (interp < 0.0f)   interp = 0.0f;
                if (interp > 255.0f) interp = 255.0f;

                const uint8_t base = 255 - depth;
                output = static_cast<uint8_t>(base + (interp / 255.0f) * depth);
            }
            break;
        }

        case State::Idle:
        case State::Armed:
        default:
            output = 255;  // bypass
            break;
    }

    return output;
}

} // namespace ui
