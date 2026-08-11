#include "DSP/SpectralPeakDetector.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

void SpectralPeakDetector::prepare (int newFftSize, double newSampleRate, int newMaxPeaks)
{
    fftSize = newFftSize;
    sampleRate = newSampleRate;
    numBins = fftSize / 2 + 1;
    maxPeaks = std::clamp (newMaxPeaks, 1, kMaxSpectralPeaks);
    candidateIndices.assign (static_cast<size_t> (numBins), 0);
    reset();
}

void SpectralPeakDetector::reset() noexcept
{
}

int SpectralPeakDetector::detect (std::span<const float> magnitude,
                                  float noiseFloorLinear,
                                  float minSnrDb,
                                  SpectralPeak* outPeaks,
                                  int outCapacity) noexcept
{
    if (outPeaks == nullptr || outCapacity <= 0 || numBins <= 3)
        return 0;

    const int n = std::min (numBins, static_cast<int> (magnitude.size()));
    const float floorMag = std::max (noiseFloorLinear, 1.0e-12f);
    const float minRatio = std::pow (10.0f, minSnrDb / 20.0f);
    const float minMag = floorMag * minRatio;

    int numCandidates = 0;
    for (int k = 2; k < n - 2; ++k)
    {
        const float m = magnitude[static_cast<size_t> (k)];
        if (m < minMag)
            continue;
        if (m >= magnitude[static_cast<size_t> (k - 1)]
            && m >= magnitude[static_cast<size_t> (k + 1)]
            && m >= magnitude[static_cast<size_t> (k - 2)]
            && m >= magnitude[static_cast<size_t> (k + 2)])
        {
            candidateIndices[static_cast<size_t> (numCandidates++)] = k;
        }
    }

    // Sort candidates by magnitude descending (insertion on indices via simple selection of top).
    const int take = std::min ({ numCandidates, maxPeaks, outCapacity });

    for (int i = 0; i < take; ++i)
    {
        int best = i;
        for (int j = i + 1; j < numCandidates; ++j)
        {
            if (magnitude[static_cast<size_t> (candidateIndices[static_cast<size_t> (j)])]
                > magnitude[static_cast<size_t> (candidateIndices[static_cast<size_t> (best)])])
                best = j;
        }
        std::swap (candidateIndices[static_cast<size_t> (i)],
                   candidateIndices[static_cast<size_t> (best)]);
    }

    const float binHz = static_cast<float> (sampleRate / static_cast<double> (fftSize));

    for (int i = 0; i < take; ++i)
    {
        const int k = candidateIndices[static_cast<size_t> (i)];
        const float alpha = magnitude[static_cast<size_t> (k - 1)];
        const float beta  = magnitude[static_cast<size_t> (k)];
        const float gamma = magnitude[static_cast<size_t> (k + 1)];

        float delta = 0.0f;
        const float denom = alpha - 2.0f * beta + gamma;
        if (std::abs (denom) > 1.0e-12f)
            delta = 0.5f * (alpha - gamma) / denom;

        delta = std::clamp (delta, -0.5f, 0.5f);
        const float bin = static_cast<float> (k) + delta;
        // Parabolic magnitude estimate
        const float mag = beta - 0.25f * (alpha - gamma) * delta;

        auto& peak = outPeaks[i];
        peak.bin = bin;
        peak.frequencyHz = bin * binHz;
        peak.magnitude = std::max (mag, 0.0f);
        peak.snrDb = 20.0f * std::log10 (std::max (peak.magnitude, 1.0e-12f) / floorMag);
        peak.valid = true;
    }

    for (int i = take; i < outCapacity && i < maxPeaks; ++i)
        outPeaks[i] = {};

    return take;
}

} // namespace ColorMap
