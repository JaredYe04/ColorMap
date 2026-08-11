#pragma once

#include "DSP/SpectralTypes.h"

#include <span>
#include <vector>

namespace ColorMap
{

class SpectralPeakDetector
{
public:
    void prepare (int fftSize, double sampleRate, int maxPeaks = kMaxSpectralPeaks);
    void reset() noexcept;

    /**
     * Detect local maxima above noise floor with parabolic bin interpolation.
     * Writes up to maxPeaks into `outPeaks` (preallocated). Returns peak count.
     * Realtime-safe after prepare.
     */
    int detect (std::span<const float> magnitude,
                float noiseFloorLinear,
                float minSnrDb,
                SpectralPeak* outPeaks,
                int outCapacity) noexcept;

private:
    int fftSize = 0;
    int numBins = 0;
    double sampleRate = 44100.0;
    int maxPeaks = kMaxSpectralPeaks;
    std::vector<int> candidateIndices;
};

} // namespace ColorMap
