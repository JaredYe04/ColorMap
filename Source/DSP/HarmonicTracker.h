#pragma once

#include "DSP/SpectralTypes.h"

#include <array>
#include <span>

namespace ColorMap
{

/**
 * Groups spectral peaks into harmonic partials around an F0 estimate,
 * and tracks them across frames with nearest-neighbor assignment.
 */
class HarmonicTracker
{
public:
    void prepare (int maxPartials = kMaxHarmonicPartials);
    void reset() noexcept;

    /**
     * Update tracked partials from current peaks + F0.
     * Returns number of active partials. Realtime-safe after prepare.
     */
    int process (const PitchEstimate& pitch,
                 const SpectralPeak* peaks,
                 int peakCount,
                 std::span<const float> phaseBins) noexcept;

    const HarmonicPartial* getPartials() const noexcept { return partials.data(); }
    int getActiveCount() const noexcept { return activeCount; }

private:
    void groupFromPeaks (const PitchEstimate& pitch,
                         const SpectralPeak* peaks,
                         int peakCount,
                         std::span<const float> phaseBins) noexcept;

    std::array<HarmonicPartial, kMaxHarmonicPartials> partials {};
    std::array<HarmonicPartial, kMaxHarmonicPartials> scratch {};
    int maxPartials = kMaxHarmonicPartials;
    int activeCount = 0;
    int nextId = 1;
};

} // namespace ColorMap
