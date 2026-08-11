#pragma once

#include <cmath>
#include <span>
#include <vector>

namespace ColorMap
{

/**
 * Spectral flux based transient / noise confidence estimators.
 * prepare() allocates; process is RT-safe.
 */
class TransientNoiseEstimator
{
public:
    void prepare (int numBins);
    void reset() noexcept;

    /** Returns transientConfidence in 0..1 (high = attack / change). */
    float processTransient (std::span<const float> magnitude) noexcept;

    /** Returns noiseConfidence in 0..1 (high = noise-like / flat spectrum). */
    float processNoise (std::span<const float> magnitude, float noiseFloorLinear) noexcept;

    float getTransient() const noexcept { return transientConf; }
    float getNoise() const noexcept { return noiseConf; }

private:
    int numBins = 0;
    std::vector<float> prevMag;
    float transientConf = 0.0f;
    float noiseConf = 0.0f;
};

} // namespace ColorMap
