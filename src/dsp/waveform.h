#pragma once

namespace dsp {

// Base class for all oscillator waveforms.
// sample() returns a normalised value in [0.0, 1.0] for a given angle in [0, 2π).
class Waveform {
public:
    virtual float sample(float angle) const = 0;
    virtual ~Waveform() = default;
};

class SineWave final : public Waveform {
public:
    float sample(float angle) const override;
};

class TriangleWave final : public Waveform {
public:
    float sample(float angle) const override;
};

class PercWave final : public Waveform {
public:
    float sample(float angle) const override;
};

class SquareWave final : public Waveform {
public:
    float sample(float angle) const override;
};

} // namespace dsp
