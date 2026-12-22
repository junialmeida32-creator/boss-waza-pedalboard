#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

/**
 * Safety limiter for the final output: no latency, both channels share one gain, and the signal is left
 * bit-exact while it stays under the ceiling.
 */
class OutputLimiter final
{
public:
    static constexpr float kCeiling = 0.966f; // -0.3 dBFS

    void prepare(double sampleRate) noexcept
    {
        releaseCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(std::max(8000.0, sampleRate) * 0.080));
        gain         = 1.0f;
    }

    void process(juce::AudioBuffer<float>& buffer) noexcept
    {
        const int numSamples  = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        for (int i = 0; i < numSamples; ++i)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                peak = std::max(peak, std::abs(buffer.getSample(ch, i)));

            gain += (1.0f - gain) * releaseCoeff;
            if (gain > 0.999f) // 0.01 dB; float rounding would stall the release just short of 1
                gain = 1.0f;
            if (peak * gain > kCeiling)
                gain = kCeiling / peak;

            if (gain < 1.0f)
                for (int ch = 0; ch < numChannels; ++ch)
                    buffer.setSample(ch, i, buffer.getSample(ch, i) * gain);
        }
    }

private:
    float releaseCoeff = 0.001f;
    float gain         = 1.0f;
};

} // namespace BossBD2Sim::DSP
