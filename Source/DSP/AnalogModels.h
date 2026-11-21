#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

/**
 * @brief Virtual voltage calibration constants for a 9V DC pedal circuit
 *        biased at Vref = 4.5V (symmetric +-4.5V AC-coupled rails).
 *
 * Nominal Hi-Z guitar input (~ -18 dBFS = 0.12589254f) maps to ~0.566 V
 * in the analog domain, while 0 dBFS (1.0f) corresponds to the +-4.5V rail.
 */
struct VoltageCalibration
{
    static constexpr float kSupplyVoltage     = 9.0f;
    static constexpr float kHalfSupplyRail    = 4.5f;
    static constexpr float kNominalDbfs       = -18.0f;
    static constexpr float kNominalDigital    = 0.125892541f; // 10^(-18/20)
    static constexpr float kDigitalToVolts    = kHalfSupplyRail;
    static constexpr float kVoltsToDigital    = 1.0f / kHalfSupplyRail;

    [[nodiscard]] static inline float toVolts(float digitalSample) noexcept
    {
        return digitalSample * kDigitalToVolts;
    }

    [[nodiscard]] static inline float toDigital(float volts) noexcept
    {
        return volts * kVoltsToDigital;
    }
};

/**
 * @brief Zero-allocation 1-pole Topology-Preserving Transform (TPT) RC filter.
 *
 * Suitable for audio-thread execution at both base and oversampled rates.
 */
class OnePoleTPT
{
public:
    void prepare(double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        updateCoefficient();
        reset();
    }

    void setCutoff(float newCutoffHz) noexcept
    {
        const float maxCutoff = static_cast<float>(sampleRate) * 0.45f;
        cutoffHz = std::clamp(newCutoffHz, 1.0f, std::max(10.0f, maxCutoff));
        updateCoefficient();
    }

    void reset() noexcept
    {
        state = 0.0f;
    }

    [[nodiscard]] inline float processLowPass(float input) noexcept
    {
        const float v  = (input - state) * coeffG;
        const float lp = v + state;
        state          = lp + v;
        return lp;
    }

    [[nodiscard]] inline float processHighPass(float input) noexcept
    {
        return input - processLowPass(input);
    }

    inline void processSplit(float input, float& outLowPass, float& outHighPass) noexcept
    {
        outLowPass  = processLowPass(input);
        outHighPass = input - outLowPass;
    }

private:
    void updateCoefficient() noexcept
    {
        const float wd = std::numbers::pi_v<float> * cutoffHz / static_cast<float>(sampleRate);
        const float g  = std::tan(wd);
        coeffG         = g / (1.0f + g);
    }

    double sampleRate = 44100.0;
    float cutoffHz    = 1000.0f;
    float coeffG      = 0.0f;
    float state       = 0.0f;
};

/**
 * @brief Discrete nonlinear gain stage modeling a JFET + BJT op-amp topology
 *        with silicon clipping diodes (e.g., 1SS133) and +-4.5V supply rails.
 *
 * Operates in virtual volts around 0V (AC-coupled +-4.5V swing).
 */
class DiscreteGainStage
{
public:
    struct Params
    {
        float linearGain          = 1.0f;  // Stage voltage gain
        float diodeThresholdPos   = 0.68f; // Positive silicon diode knee (V)
        float diodeThresholdNeg   = 0.72f; // Negative silicon diode knee (V, subtle asymmetry)
        float diodeSoftness       = 0.35f; // Smoothness of diode conduction knee (V)
        float jfetAsymmetryBias   = 0.04f; // Subtle even-harmonic JFET/BJT bias
        float railLimit           = VoltageCalibration::kHalfSupplyRail;
    };

    /**
     * @brief Processes a single sample in virtual volts.
     */
    [[nodiscard]] static inline float processSample(float inputVolts, const Params& p) noexcept
    {
        // 1. Discrete JFET/BJT amplification with subtle bias asymmetry
        const float driven = inputVolts * p.linearGain;
        const float jfetShaped = driven + p.jfetAsymmetryBias * (driven * driven)
                                 / (1.0f + std::abs(driven));

        // 2. Asymmetric silicon diode soft/hard clipping network
        float clipped = jfetShaped;
        if (jfetShaped > p.diodeThresholdPos)
        {
            const float excess = jfetShaped - p.diodeThresholdPos;
            clipped = p.diodeThresholdPos + p.diodeSoftness * std::tanh(excess / p.diodeSoftness);
        }
        else if (jfetShaped < -p.diodeThresholdNeg)
        {
            const float excess = -jfetShaped - p.diodeThresholdNeg;
            clipped = -(p.diodeThresholdNeg + p.diodeSoftness * std::tanh(excess / p.diodeSoftness));
        }

        // 3. Smooth +-4.5V supply rail saturation
        return p.railLimit * std::tanh(clipped / p.railLimit);
    }
};

} // namespace BossBD2Sim::DSP
