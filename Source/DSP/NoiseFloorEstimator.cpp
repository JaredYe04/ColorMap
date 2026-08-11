#include "DSP/NoiseFloorEstimator.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

void NoiseFloorEstimator::prepare (int bins)
{
    numBins = std::max (0, bins);
    scratch.assign (static_cast<size_t> (numBins), 0.0f);
    reset();
}

void NoiseFloorEstimator::reset() noexcept
{
    lastFloor = 1.0e-6f;
}

float NoiseFloorEstimator::estimate (std::span<const float> magnitude) noexcept
{
    const int n = std::min (numBins, static_cast<int> (magnitude.size()));
    if (n <= 4)
        return lastFloor;

    // Skip DC; use interior bins.
    const int start = 1;
    const int count = std::max (1, n - start - 1);

    for (int i = 0; i < count; ++i)
        scratch[static_cast<size_t> (i)] = magnitude[static_cast<size_t> (start + i)];

    // Partial select ~20th percentile (robust noise proxy).
    const int idx = std::clamp (count / 5, 0, count - 1);
    std::nth_element (scratch.begin(), scratch.begin() + idx, scratch.begin() + count);
    float floorMag = scratch[static_cast<size_t> (idx)];

    // Smooth lightly toward previous estimate.
    constexpr float alpha = 0.2f;
    lastFloor = (1.0f - alpha) * lastFloor + alpha * std::max (floorMag, 1.0e-9f);
    return lastFloor;
}

} // namespace ColorMap
