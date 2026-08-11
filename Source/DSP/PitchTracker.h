#pragma once

#include "DSP/SpectralTypes.h"

#include <span>
#include <vector>

namespace ColorMap
{

/**
 * Hybrid pitch tracker: Harmonic Product Spectrum + harmonicity scoring.
 * Optional spectral autocorrelation refinement via IFFT of power spectrum.
 * Search range ~20–2000 Hz. All buffers preallocated in prepare().
 */
class PitchTracker
{
public:
    void prepare (int fftSize, double sampleRate);
    void reset() noexcept;

    PitchEstimate process (std::span<const float> magnitude,
                           const SpectralPeak* peaks,
                           int peakCount) noexcept;

    PitchEstimate getLast() const noexcept { return last; }

private:
    float scoreCandidate (float f0Hz,
                          std::span<const float> magnitude,
                          const SpectralPeak* peaks,
                          int peakCount) const noexcept;

    int fftSize = 0;
    int numBins = 0;
    double sampleRate = 44100.0;
    float binHz = 1.0f;

    std::vector<float> hps;
    std::vector<float> power;
    std::vector<float> acfWork; // 2 * fftSize for real IFFT-style scratch if needed

    PitchEstimate last {};
    float smoothedHz = 0.0f;
};

} // namespace ColorMap
