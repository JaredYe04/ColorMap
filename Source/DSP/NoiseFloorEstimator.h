#pragma once

#include <span>
#include <vector>

namespace ColorMap
{

/**
 * Estimates a spectral noise floor (linear magnitude) from the magnitude spectrum.
 * Uses a low percentile of magnitudes in log space — prepare() allocates.
 */
class NoiseFloorEstimator
{
public:
    void prepare (int numBins);
    void reset() noexcept;

    /** Returns linear magnitude noise floor estimate. Realtime-safe after prepare. */
    float estimate (std::span<const float> magnitude) noexcept;

    float getLastFloor() const noexcept { return lastFloor; }

private:
    std::vector<float> scratch;
    float lastFloor = 1.0e-6f;
    int numBins = 0;
};

} // namespace ColorMap
