#include "DSP/TransientNoiseEstimator.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

void TransientNoiseEstimator::prepare (int bins)
{
    numBins = std::max (0, bins);
    prevMag.assign (static_cast<size_t> (numBins), 0.0f);
    reset();
}

void TransientNoiseEstimator::reset() noexcept
{
    std::fill (prevMag.begin(), prevMag.end(), 0.0f);
    transientConf = 0.0f;
    noiseConf = 0.0f;
}

float TransientNoiseEstimator::processTransient (std::span<const float> magnitude) noexcept
{
    const int n = std::min (numBins, static_cast<int> (magnitude.size()));
    if (n < 8)
        return transientConf;

    float posFlux = 0.0f;
    float energy = 0.0f;
    for (int k = 1; k < n; ++k)
    {
        const float m = magnitude[static_cast<size_t> (k)];
        const float p = prevMag[static_cast<size_t> (k)];
        posFlux += std::max (0.0f, m - p);
        energy += m;
        prevMag[static_cast<size_t> (k)] = m;
    }

    const float norm = posFlux / std::max (energy, 1.0e-6f);
    const float instant = std::clamp (norm * 4.0f, 0.0f, 1.0f);
    transientConf = 0.6f * transientConf + 0.4f * instant;
    return transientConf;
}

float TransientNoiseEstimator::processNoise (std::span<const float> magnitude,
                                             float noiseFloorLinear) noexcept
{
    const int n = std::min (numBins, static_cast<int> (magnitude.size()));
    if (n < 16)
        return noiseConf;

    // Peak-to-floor ratio low → noisier.
    float peak = 0.0f;
    float sum = 0.0f;
    for (int k = 2; k < n - 2; ++k)
    {
        const float m = magnitude[static_cast<size_t> (k)];
        peak = std::max (peak, m);
        sum += m;
    }
    const float mean = sum / static_cast<float> (n);
    const float floor = std::max (noiseFloorLinear, 1.0e-9f);
    const float crest = peak / std::max (mean, floor);

    // crest high (tonal) → noiseConf low
    const float instant = std::clamp (1.0f - std::log10 (std::max (crest, 1.0f)) / 2.0f, 0.0f, 1.0f);
    noiseConf = 0.7f * noiseConf + 0.3f * instant;
    return noiseConf;
}

} // namespace ColorMap
