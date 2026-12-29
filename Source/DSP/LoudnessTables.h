#pragma once

#include "LoudnessTrim.h"

/**
 * Measured loudness trims (dB). Each value makes the stage as loud as its input for a guitar-like signal
 * peaking at -12 dBFS (K-weighted level), with the stage's other knobs at their defaults.
 */
namespace BossBD2Sim::DSP::LoudnessTables
{

// J-BL: Standard, Custom
inline constexpr std::array<LoudnessCurve, 2> kBd2 {{
    {{ -1.6f, -6.9f, -12.3f, -13.6f, -13.9f }},
    {{ -4.2f, -8.8f, -12.6f, -13.5f, -13.7f }}
}};

// J-OD, J-SD (and J-SDC Standard), J-SDC Custom
inline constexpr std::array<LoudnessCurve, 3> kOverdrive {{
    {{ -0.6f, -8.4f, -14.3f, -17.4f, -19.2f }},
    {{ 1.0f, -7.0f, -13.0f, -16.1f, -17.8f }},
    {{ -1.6f, -11.2f, -17.4f, -20.3f, -21.8f }}
}};

// J-VT OD-1 model
inline constexpr std::array<LoudnessCurve, 1> kPx1Od1 {{
    {{ -3.5f, -11.5f, -17.1f, -20.3f, -22.2f }}
}};

// J-VT DS-1 model
inline constexpr std::array<LoudnessCurve, 1> kPx1Ds1 {{
    {{ 0.9f, -7.7f, -12.9f, -15.3f, -16.5f }}
}};

// J-VT T-Wah model
inline constexpr std::array<LoudnessCurve, 1> kPx1Wah {{
    {{ -3.9f, -3.9f, -3.9f, -3.9f, -3.9f }}
}};

// J-BT (RE, NAT, CE): only noon is matched, so GAIN still works as a booster
inline constexpr std::array<LoudnessCurve, 3> kBp1w {{
    {{ -13.1f, -13.1f, -13.1f, -13.1f, -13.1f }},
    {{ -8.6f, -8.6f, -8.6f, -8.6f, -8.6f }},
    {{ -14.5f, -14.5f, -14.5f, -14.5f, -14.5f }}
}};

// J-DRB driven path
inline constexpr std::array<LoudnessCurve, 1> kBb1x {{
    {{ -4.7f, -11.8f, -16.3f, -18.3f, -19.1f }}
}};

// J-AC: 11 amps on channel A, then the same 11 on channel B
inline constexpr std::array<LoudnessCurve, 22> kIr2 {{
    {{ -0.8f, -3.9f, -8.1f, -12.3f, -16.1f }},
    {{ -0.7f, -4.0f, -8.6f, -13.1f, -17.0f }},
    {{ -4.0f, -8.0f, -13.5f, -18.2f, -21.4f }},
    {{ -4.3f, -8.5f, -14.2f, -18.9f, -22.2f }},
    {{ -7.0f, -11.1f, -16.5f, -20.6f, -23.2f }},
    {{ -9.0f, -13.3f, -18.6f, -22.3f, -24.4f }},
    {{ -11.3f, -15.3f, -20.0f, -22.9f, -24.5f }},
    {{ -12.9f, -16.8f, -21.2f, -23.9f, -25.3f }},
    {{ -12.8f, -16.8f, -21.1f, -23.7f, -25.0f }},
    {{ -13.5f, -17.2f, -21.2f, -23.6f, -24.8f }},
    {{ -12.9f, -16.8f, -21.0f, -23.5f, -24.8f }},
    {{ -4.4f, -7.5f, -11.6f, -15.7f, -19.3f }},
    {{ -4.3f, -7.6f, -12.1f, -16.5f, -20.1f }},
    {{ -7.5f, -11.5f, -16.8f, -21.1f, -23.9f }},
    {{ -7.9f, -12.0f, -17.5f, -21.8f, -24.6f }},
    {{ -10.5f, -14.5f, -19.5f, -23.1f, -25.3f }},
    {{ -12.4f, -16.6f, -21.4f, -24.5f, -26.2f }},
    {{ -14.6f, -18.3f, -22.4f, -24.9f, -26.2f }},
    {{ -16.1f, -19.7f, -23.6f, -25.8f, -26.9f }},
    {{ -16.0f, -19.6f, -23.4f, -25.6f, -26.6f }},
    {{ -16.6f, -20.0f, -23.4f, -25.4f, -26.3f }},
    {{ -16.1f, -19.6f, -23.3f, -25.3f, -26.4f }}
}};

// J-IR amps
inline constexpr std::array<LoudnessCurve, 11> kIr200 {{
    {{ 1.8f, 0.6f, -2.4f, -5.8f, -8.9f }},
    {{ 2.2f, 1.0f, -1.7f, -4.9f, -8.0f }},
    {{ 1.1f, -0.7f, -4.5f, -8.5f, -12.0f }},
    {{ -3.2f, -5.8f, -10.5f, -14.9f, -18.2f }},
    {{ -2.3f, -4.7f, -9.4f, -13.7f, -17.1f }},
    {{ -8.2f, -11.9f, -17.4f, -21.2f, -23.4f }},
    {{ -5.9f, -9.1f, -14.6f, -18.8f, -21.5f }},
    {{ -9.6f, -13.4f, -18.8f, -22.1f, -24.0f }},
    {{ 0.8f, -0.5f, -3.5f, -6.9f, -10.1f }},
    {{ -4.9f, -8.2f, -13.8f, -18.2f, -21.0f }},
    {{ -1.2f, -3.5f, -7.8f, -12.1f, -15.6f }}
}};

// Amp panel: 6 Katana voicings, JC-120, AC-22LX, Acoustic Singer, 3 Katana-Bass types
inline constexpr std::array<LoudnessCurve, 12> kAmpStage {{
    {{ 0.3f, -2.5f, -5.3f, -7.9f, -10.4f }},
    {{ -4.9f, -8.8f, -12.3f, -15.5f, -18.1f }},
    {{ -15.6f, -18.7f, -20.7f, -21.9f, -22.4f }},
    {{ -20.2f, -21.3f, -21.7f, -21.9f, -21.9f }},
    {{ -20.9f, -21.1f, -21.2f, -21.2f, -21.3f }},
    {{ 1.7f, -0.7f, -3.0f, -5.3f, -7.5f }},
    {{ 2.3f, -6.6f, -10.8f, -13.5f, -15.5f }},
    {{ 2.0f, -5.2f, -9.0f, -11.6f, -13.5f }},
    {{ 3.6f, -3.6f, -7.5f, -10.1f, -12.0f }},
    {{ 1.1f, -2.5f, -5.8f, -8.2f, -10.0f }},
    {{ 0.6f, -1.6f, -4.2f, -6.3f, -8.2f }},
    {{ -1.5f, -6.2f, -9.9f, -12.5f, -14.2f }}
}};

// Table-driven drives: J-DS, J-DT turbo I and II, J-MP, J-MZ, J-ODD, J-ODX, J-DSX (by drive knob)
inline constexpr std::array<LoudnessCurve, 8> kExtraDrive {{
    {{ -3.87f, -5.31f, -5.84f, -5.99f, -6.05f }},
    {{ -6.92f, -8.16f, -8.58f, -8.69f, -8.72f }},
    {{ -11.99f, -12.71f, -12.82f, -12.84f, -12.85f }},
    {{ -8.23f, -8.46f, -8.47f, -8.46f, -8.46f }},
    {{ -8.77f, -10.37f, -10.82f, -10.91f, -10.93f }},
    {{ -5.94f, -7.88f, -8.98f, -9.49f, -9.69f }},
    {{ -4.34f, -8.94f, -11.05f, -12.03f, -12.59f }},
    {{ -9.81f, -11.29f, -11.81f, -11.99f, -12.06f }}
}};

// J-CS by sustain knob
inline constexpr std::array<LoudnessCurve, 1> kCs3 {{
    {{ 0.00f, 1.09f, 5.44f, 11.21f, 17.24f }}
}};

// J-WH Vintage and Encorpado, by pedal position
inline constexpr std::array<LoudnessCurve, 2> kPw3 {{
    {{ -2.47f, -2.69f, -3.94f, -4.37f, -4.12f }},
    {{ 2.23f, -0.87f, -2.46f, -2.80f, -2.44f }}
}};

} // namespace BossBD2Sim::DSP::LoudnessTables
