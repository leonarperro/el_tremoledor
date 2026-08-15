#pragma once
#include <stdint.h>
#include "../hal/controls.h"
#include "../ui/color.h"
#include "../config.h"

namespace ui {

// Pattern recorder / player for tremolo mode 4.
//
// State machine:
//   Idle    → button tap sequence (4 within kArmingWindow_ms) → Armed
//   Idle    + hasRec + single tap → Playing (replay existing recording)
//   Armed   + button press        → Recording (resets buffer)
//   Recording + button release    → Playing (if buffer non-empty)
//   Playing + button press        → Idle
//   Recording: buffer full        → auto-transition to Playing
class PatternRecorder {
public:
    // Returns PWM output (0-255).
    // angle: current LFO angle in [0, 2π), used to index the recorded buffer.
    // dt_us: microseconds elapsed since last call, used to gate recording samples.
    uint8_t  process(const hal::Controls& ctrl, float angle, uint8_t depth, uint32_t dt_us);

    LedColor ledColor() const { return ledColor_; }

private:
    enum class State : uint8_t { Idle, Armed, Recording, Playing };

    State    state_       = State::Idle;
    bool     hasRec_      = false;

    uint8_t  samples_[kPatternCapacity] = {};
    uint16_t sampleCount_ = 0;
    uint32_t recordAccum_ = 0;  // µs accumulated toward next sample gate

    // Edge-detection state
    bool     lastBtn_     = false;

    // Tap-counting for arming
    uint32_t lastEdgeMs_  = 0;
    uint8_t  tapCount_    = 0;

    LedColor ledColor_    = LedColor::off();

    void onPress(const hal::Controls& ctrl);
    void onRelease();
    void updateLed();
};

} // namespace ui
