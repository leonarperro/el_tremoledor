#include "pattern.h"
#include <Arduino.h>
#include <math.h>

namespace ui {

namespace {
    constexpr float kTwoPi = 6.28318530f;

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

uint8_t PatternRecorder::process(const hal::Controls& ctrl, float angle, uint8_t depth) {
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
            // Store envelope sample; auto-stop if buffer full.
            if (sampleCount_ < kPatternCapacity) {
                samples_[sampleCount_++] = ctrl.envelope;
            } else {
                // Buffer full → automatically switch to Playing.
                hasRec_ = true;
                state_  = State::Playing;
            }
            // Pass envelope through so user can monitor the guitar signal.
            output = ctrl.envelope;
            break;
        }

        case State::Playing: {
            if (sampleCount_ > 0) {
                const float normIdx = angle / kTwoPi;
                const uint16_t idx = static_cast<uint16_t>(normIdx * sampleCount_);
                const uint8_t  sample = samples_[idx < sampleCount_ ? idx : sampleCount_ - 1];
                // Output: base (255-depth) + recorded envelope contribution scaled to depth.
                const uint8_t base = 255 - depth;
                output = static_cast<uint8_t>(base + (sample / 255.0f) * depth);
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
