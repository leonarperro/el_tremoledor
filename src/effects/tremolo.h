#pragma once
#include "effect.h"
#include "../dsp/waveform.h"
#include "../ui/pattern.h"

namespace effects {

class Tremolo final : public Effect {
public:
    uint8_t  process(const hal::Controls& ctrl, uint32_t dt_us) override;
    LedColor ledColor() const override { return ledColor_; }

private:
    // Waveform instances (no heap allocation).
    dsp::SineWave     sine_;
    dsp::TriangleWave triangle_;
    dsp::PercWave     perc_;
    dsp::SquareWave   square_;

    const dsp::Waveform* waveform_ = &sine_;

    float    angle_    = 0.0f;
    uint8_t  lastMode_ = 0xFF;  // sentinel: force waveform selection on first loop
    LedColor ledColor_ = LedColor::off();

    ui::PatternRecorder pattern_;
};

} // namespace effects
