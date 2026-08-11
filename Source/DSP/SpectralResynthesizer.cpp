#include "DSP/SpectralResynthesizer.h"
#include "Utils/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

void SpectralResynthesizer::prepare (int newFftSize, double newSampleRate, int newHopSize)
{
    fftSize = newFftSize;
    sampleRate = newSampleRate;
    hopSize = std::max (1, newHopSize);
    numBins = fftSize / 2 + 1;
    binHz = static_cast<float> (sampleRate / static_cast<double> (fftSize));

    newMag.assign (static_cast<size_t> (numBins), 0.0f);
    newPhase.assign (static_cast<size_t> (numBins), 0.0f);
    phaseAdvance.assign (static_cast<size_t> (numBins), 0.0f);
    reset();
}

void SpectralResynthesizer::reset() noexcept
{
    std::fill (newMag.begin(), newMag.end(), 0.0f);
    std::fill (newPhase.begin(), newPhase.end(), 0.0f);
    std::fill (phaseAdvance.begin(), phaseAdvance.end(), 0.0f);
}

void SpectralResynthesizer::deposit (float dstHz, float magnitude, float& phaseState) noexcept
{
    if (dstHz < binHz || dstHz > sampleRate * 0.49f || magnitude <= 0.0f)
        return;

    const float dstBinF = dstHz / binHz;
    const int dstBin = std::clamp (static_cast<int> (dstBinF + 0.5f), 1, numBins - 2);

    const float omega = MathUtils::twoPi * dstHz / static_cast<float> (sampleRate);
    phaseState += omega * static_cast<float> (hopSize);
    float ph = std::fmod (phaseState, MathUtils::twoPi);
    if (ph < 0.0f)
        ph += MathUtils::twoPi;

    const float frac = dstBinF - static_cast<float> (dstBin);
    newMag[static_cast<size_t> (dstBin)] += magnitude * (1.0f - std::abs (frac));
    newPhase[static_cast<size_t> (dstBin)] = ph;

    if (frac > 0.0f && dstBin + 1 < numBins)
    {
        newMag[static_cast<size_t> (dstBin + 1)] += magnitude * frac;
        newPhase[static_cast<size_t> (dstBin + 1)] = ph;
    }
    else if (frac < 0.0f && dstBin - 1 > 0)
    {
        newMag[static_cast<size_t> (dstBin - 1)] += magnitude * (-frac);
        newPhase[static_cast<size_t> (dstBin - 1)] = ph;
    }
}

void SpectralResynthesizer::remappedPartials (SpectralFrame& frame,
                                              const HarmonicPartial* partials,
                                              int partialCount,
                                              float frequencyRatio) noexcept
{
    RemapParams p;
    p.frequencyRatio = frequencyRatio;
    remappedPartials (frame, partials, partialCount, nullptr, 0, p);
}

void SpectralResynthesizer::remappedPartials (SpectralFrame& frame,
                                              const HarmonicPartial* partials,
                                              int partialCount,
                                              const TargetNote* targets,
                                              int targetCount,
                                              const RemapParams& params) noexcept
{
    if (numBins <= 0 || static_cast<int> (frame.magnitude.size()) < numBins)
        return;
    if (partials == nullptr || partialCount <= 0)
        return;

    const float stretch = std::clamp (params.harmonicStretch, -1.0f, 1.0f);
    // stretchExponent: 1 = normal, >1 expand, <1 compress
    const float stretchExp = std::pow (2.0f, stretch); // -1→0.5, 0→1, +1→2

    const bool useMulti = targets != nullptr && targetCount > 0;
    const float ratio = params.frequencyRatio;
    if (! useMulti && (std::abs (ratio - 1.0f) < 0.0005f && std::abs (stretch) < 0.001f))
        return;
    if (! useMulti && (ratio < 0.25f || ratio > 4.0f))
        return;

    const float residualKeep = std::clamp (params.noisePreserve, 0.0f, 1.0f);

    for (int k = 0; k < numBins; ++k)
    {
        newMag[static_cast<size_t> (k)] = frame.magnitude[static_cast<size_t> (k)] * residualKeep;
        newPhase[static_cast<size_t> (k)] = frame.phase[static_cast<size_t> (k)];
    }

    // Pick top weighted targets for split (cap).
    std::array<TargetNote, kMaxMultiTargets> top {};
    int topN = 0;
    if (useMulti)
    {
        for (int i = 0; i < targetCount; ++i)
        {
            if (targets[i].frequencyHz < 30.0f)
                continue;
            if (topN < kMaxMultiTargets)
            {
                top[static_cast<size_t> (topN++)] = targets[i];
            }
            else
            {
                // Replace weakest
                int weakest = 0;
                for (int t = 1; t < topN; ++t)
                    if (top[static_cast<size_t> (t)].weight < top[static_cast<size_t> (weakest)].weight)
                        weakest = t;
                if (targets[i].weight > top[static_cast<size_t> (weakest)].weight)
                    top[static_cast<size_t> (weakest)] = targets[i];
            }
        }
    }

    for (int i = 0; i < partialCount; ++i)
    {
        const auto& p = partials[i];
        if (! p.active || p.magnitude <= 0.0f || p.frequencyHz < 20.0f)
            continue;

        const int h = std::max (1, p.harmonicIndex);
        const float hStretch = std::pow (static_cast<float> (h), stretchExp);

        // Carve source
        const int srcBin = std::clamp (static_cast<int> (p.frequencyHz / binHz + 0.5f), 1, numBins - 2);
        for (int d = -1; d <= 1; ++d)
        {
            const int b = srcBin + d;
            if (b > 0 && b < numBins)
                newMag[static_cast<size_t> (b)] *= (0.1f + 0.4f * residualKeep);
        }

        float& phState = phaseAdvance[static_cast<size_t> (srcBin)];

        if (topN >= 2)
        {
            float wSum = 0.0f;
            for (int t = 0; t < topN; ++t)
                wSum += std::max (0.05f, top[static_cast<size_t> (t)].weight);
            for (int t = 0; t < topN; ++t)
            {
                const float w = std::max (0.05f, top[static_cast<size_t> (t)].weight) / wSum;
                const float dstHz = top[static_cast<size_t> (t)].frequencyHz * hStretch;
                deposit (dstHz, p.magnitude * w, phState);
            }
        }
        else if (topN == 1)
        {
            const float dstHz = top[0].frequencyHz * hStretch;
            deposit (dstHz, p.magnitude, phState);
        }
        else
        {
            // Single ratio path with stretch relative to partial's own harmonic
            const float base = p.frequencyHz / static_cast<float> (h);
            const float dstHz = base * ratio * hStretch;
            deposit (dstHz, p.magnitude, phState);
        }
    }

    for (int k = 0; k < numBins; ++k)
    {
        frame.magnitude[static_cast<size_t> (k)] = newMag[static_cast<size_t> (k)];
        frame.phase[static_cast<size_t> (k)] = newPhase[static_cast<size_t> (k)];
        frame.real[static_cast<size_t> (k)] = newMag[static_cast<size_t> (k)]
                                            * std::cos (newPhase[static_cast<size_t> (k)]);
        frame.imag[static_cast<size_t> (k)] = newMag[static_cast<size_t> (k)]
                                            * std::sin (newPhase[static_cast<size_t> (k)]);
    }
}

} // namespace ColorMap
