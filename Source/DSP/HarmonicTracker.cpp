#include "DSP/HarmonicTracker.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

void HarmonicTracker::prepare (int newMaxPartials)
{
    maxPartials = std::clamp (newMaxPartials, 1, kMaxHarmonicPartials);
    reset();
}

void HarmonicTracker::reset() noexcept
{
    partials.fill ({});
    scratch.fill ({});
    activeCount = 0;
    nextId = 1;
}

void HarmonicTracker::groupFromPeaks (const PitchEstimate& pitch,
                                      const SpectralPeak* peaks,
                                      int peakCount,
                                      std::span<const float> phaseBins) noexcept
{
    scratch.fill ({});
    int count = 0;

    if (! pitch.voiced || pitch.frequencyHz < 20.0f || peaks == nullptr)
    {
        activeCount = 0;
        return;
    }

    const float f0 = pitch.frequencyHz;
    constexpr int maxHarm = 16;

    for (int h = 1; h <= maxHarm && count < maxPartials; ++h)
    {
        const float target = f0 * static_cast<float> (h);
        int bestIdx = -1;
        float bestDist = 1.0e9f;

        for (int i = 0; i < peakCount; ++i)
        {
            if (! peaks[i].valid)
                continue;
            const float d = std::abs (peaks[i].frequencyHz - target);
            const float tol = std::max (8.0f, f0 * 0.04f);
            if (d < bestDist && d < tol)
            {
                bestDist = d;
                bestIdx = i;
            }
        }

        if (bestIdx < 0)
            continue;

        auto& p = scratch[static_cast<size_t> (count)];
        p.frequencyHz = peaks[bestIdx].frequencyHz;
        p.magnitude = peaks[bestIdx].magnitude;
        p.harmonicIndex = h;
        p.active = true;
        p.age = 1;

        const int bin = std::clamp (static_cast<int> (peaks[bestIdx].bin + 0.5f),
                                    0, static_cast<int> (phaseBins.size()) - 1);
        p.phase = phaseBins.empty() ? 0.0f : phaseBins[static_cast<size_t> (bin)];
        ++count;
    }

    // Nearest-neighbor track association with previous partials.
    std::array<bool, kMaxHarmonicPartials> usedPrev {};
    std::array<bool, kMaxHarmonicPartials> usedNew {};

    for (int n = 0; n < count; ++n)
    {
        int bestP = -1;
        float bestCost = 1.0e9f;
        for (int p = 0; p < activeCount; ++p)
        {
            if (usedPrev[static_cast<size_t> (p)] || ! partials[static_cast<size_t> (p)].active)
                continue;
            if (partials[static_cast<size_t> (p)].harmonicIndex != scratch[static_cast<size_t> (n)].harmonicIndex
                && std::abs (partials[static_cast<size_t> (p)].frequencyHz
                             - scratch[static_cast<size_t> (n)].frequencyHz) > f0 * 0.5f)
                continue;

            const float df = partials[static_cast<size_t> (p)].frequencyHz
                           - scratch[static_cast<size_t> (n)].frequencyHz;
            const float cost = df * df;
            if (cost < bestCost)
            {
                bestCost = cost;
                bestP = p;
            }
        }

        const float maxCost = (f0 * 0.15f) * (f0 * 0.15f);
        if (bestP >= 0 && bestCost < maxCost)
        {
            usedPrev[static_cast<size_t> (bestP)] = true;
            usedNew[static_cast<size_t> (n)] = true;
            scratch[static_cast<size_t> (n)].id = partials[static_cast<size_t> (bestP)].id;
            scratch[static_cast<size_t> (n)].age = partials[static_cast<size_t> (bestP)].age + 1;
        }
    }

    for (int n = 0; n < count; ++n)
    {
        if (! usedNew[static_cast<size_t> (n)])
        {
            scratch[static_cast<size_t> (n)].id = nextId++;
            if (nextId > 1000000)
                nextId = 1;
            scratch[static_cast<size_t> (n)].age = 1;
        }
    }

    partials = scratch;
    activeCount = count;
}

int HarmonicTracker::process (const PitchEstimate& pitch,
                              const SpectralPeak* peaks,
                              int peakCount,
                              std::span<const float> phaseBins) noexcept
{
    groupFromPeaks (pitch, peaks, peakCount, phaseBins);
    return activeCount;
}

} // namespace ColorMap
