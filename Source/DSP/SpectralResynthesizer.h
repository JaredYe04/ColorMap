#pragma once

#include "DSP/SpectralTypes.h"
#include "DSP/STFTProcessor.h"

#include <array>
#include <span>
#include <vector>

namespace ColorMap
{

struct RemapParams
{
    float frequencyRatio = 1.0f;     // single-target fallback
    float harmonicStretch = 0.0f;    // -1..1 → exponent on harmonic index
    float noisePreserve = 0.5f;      // residual keep
    int   multiTargetCount = 0;      // 0 = use ratio only
};

/**
 * Phase-vocoder style partial remapping with optional multi-target energy split
 * and harmonic stretch. NOT naive bin-to-nearest-target quantization.
 */
class SpectralResynthesizer
{
public:
    static constexpr int kMaxMultiTargets = 8;

    void prepare (int fftSize, double sampleRate, int hopSize);
    void reset() noexcept;

    void remappedPartials (SpectralFrame& frame,
                           const HarmonicPartial* partials,
                           int partialCount,
                           float frequencyRatio) noexcept;

    /** Multi-target + stretch-aware remap. */
    void remappedPartials (SpectralFrame& frame,
                           const HarmonicPartial* partials,
                           int partialCount,
                           const TargetNote* targets,
                           int targetCount,
                           const RemapParams& params) noexcept;

private:
    void deposit (float dstHz, float magnitude, float& phaseState) noexcept;

    int fftSize = 0;
    int numBins = 0;
    int hopSize = 512;
    double sampleRate = 44100.0;
    float binHz = 1.0f;

    std::vector<float> newMag;
    std::vector<float> newPhase;
    std::vector<float> phaseAdvance;
};

} // namespace ColorMap
