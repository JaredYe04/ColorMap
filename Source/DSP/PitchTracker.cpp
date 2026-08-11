#include "DSP/PitchTracker.h"
#include "Music/NoteUtils.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

void PitchTracker::prepare (int newFftSize, double newSampleRate)
{
    fftSize = newFftSize;
    sampleRate = newSampleRate;
    numBins = fftSize / 2 + 1;
    binHz = static_cast<float> (sampleRate / static_cast<double> (fftSize));

    hps.assign (static_cast<size_t> (numBins), 0.0f);
    power.assign (static_cast<size_t> (numBins), 0.0f);
    acfWork.assign (static_cast<size_t> (fftSize * 2), 0.0f);
    reset();
}

void PitchTracker::reset() noexcept
{
    last = {};
    smoothedHz = 0.0f;
    std::fill (hps.begin(), hps.end(), 0.0f);
}

float PitchTracker::scoreCandidate (float f0Hz,
                                    std::span<const float> magnitude,
                                    const SpectralPeak* peaks,
                                    int peakCount) const noexcept
{
    if (f0Hz < 20.0f || f0Hz > 2000.0f)
        return 0.0f;

    float score = 0.0f;
    float weightSum = 0.0f;

    // Harmonicity: reward peaks near integer multiples of f0.
    constexpr int maxHarm = 8;
    for (int h = 1; h <= maxHarm; ++h)
    {
        const float target = f0Hz * static_cast<float> (h);
        if (target >= sampleRate * 0.45)
            break;

        float bestMag = 0.0f;
        float bestDist = 1.0e9f;

        if (peaks != nullptr && peakCount > 0)
        {
            for (int i = 0; i < peakCount; ++i)
            {
                if (! peaks[i].valid)
                    continue;
                const float d = std::abs (peaks[i].frequencyHz - target);
                if (d < bestDist)
                {
                    bestDist = d;
                    bestMag = peaks[i].magnitude;
                }
            }
        }
        else
        {
            const int bin = static_cast<int> (target / binHz + 0.5f);
            if (bin > 0 && bin < static_cast<int> (magnitude.size()))
            {
                bestMag = magnitude[static_cast<size_t> (bin)];
                bestDist = 0.0f;
            }
        }

        const float tol = std::max (binHz * 1.5f, f0Hz * 0.03f);
        const float proximity = std::exp (- (bestDist * bestDist) / (2.0f * tol * tol));
        const float w = 1.0f / static_cast<float> (h);
        score += w * proximity * bestMag;
        weightSum += w;
    }

    if (weightSum > 1.0e-6f)
        score /= weightSum;

    return score;
}

PitchEstimate PitchTracker::process (std::span<const float> magnitude,
                                     const SpectralPeak* peaks,
                                     int peakCount) noexcept
{
    PitchEstimate est {};

    const int n = std::min (numBins, static_cast<int> (magnitude.size()));
    if (n < 16)
    {
        last = est;
        return est;
    }

    // Build HPS (product of downsampled magnitude spectra).
    for (int k = 0; k < n; ++k)
        hps[static_cast<size_t> (k)] = std::max (magnitude[static_cast<size_t> (k)], 1.0e-12f);

    constexpr int maxCompress = 5;
    for (int h = 2; h <= maxCompress; ++h)
    {
        const int limit = n / h;
        for (int k = 1; k < limit; ++k)
            hps[static_cast<size_t> (k)] *= std::max (magnitude[static_cast<size_t> (k * h)], 1.0e-12f);
        for (int k = limit; k < n; ++k)
            hps[static_cast<size_t> (k)] = 0.0f;
    }

    const int minBin = std::max (1, static_cast<int> (20.0f / binHz));
    const int maxBin = std::min (n - 2, static_cast<int> (2000.0f / binHz));

    int bestBin = minBin;
    float bestHps = 0.0f;
    for (int k = minBin; k <= maxBin; ++k)
    {
        const float v = hps[static_cast<size_t> (k)];
        if (v > bestHps)
        {
            bestHps = v;
            bestBin = k;
        }
    }

    // Parabolic refine on HPS
    float delta = 0.0f;
    if (bestBin > minBin && bestBin < maxBin)
    {
        const float a = hps[static_cast<size_t> (bestBin - 1)];
        const float b = hps[static_cast<size_t> (bestBin)];
        const float c = hps[static_cast<size_t> (bestBin + 1)];
        const float denom = a - 2.0f * b + c;
        if (std::abs (denom) > 1.0e-20f)
            delta = std::clamp (0.5f * (a - c) / denom, -0.5f, 0.5f);
    }

    float f0 = (static_cast<float> (bestBin) + delta) * binHz;

    // Also evaluate peak-based candidates near HPS peak (octave errors).
    float bestScore = scoreCandidate (f0, magnitude, peaks, peakCount);
    float bestF0 = f0;

    const float candidates[5] = { f0, f0 * 0.5f, f0 * 2.0f, f0 / 3.0f, f0 * 3.0f };
    for (float cand : candidates)
    {
        if (cand < 20.0f || cand > 2000.0f)
            continue;
        const float s = scoreCandidate (cand, magnitude, peaks, peakCount);
        if (s > bestScore)
        {
            bestScore = s;
            bestF0 = cand;
        }
    }

    // Peak-list F0 guess: lowest strong peak in range as extra candidate.
    if (peaks != nullptr)
    {
        for (int i = 0; i < peakCount; ++i)
        {
            if (! peaks[i].valid)
                continue;
            const float pf = peaks[i].frequencyHz;
            if (pf < 20.0f || pf > 2000.0f)
                continue;
            const float s = scoreCandidate (pf, magnitude, peaks, peakCount);
            if (s > bestScore)
            {
                bestScore = s;
                bestF0 = pf;
            }
        }
    }

    // Confidence from HPS prominence + harmonicity score.
    float meanHps = 0.0f;
    int meanCount = 0;
    for (int k = minBin; k <= maxBin; k += 4)
    {
        meanHps += hps[static_cast<size_t> (k)];
        ++meanCount;
    }
    meanHps = (meanCount > 0) ? meanHps / static_cast<float> (meanCount) : 1.0e-12f;
    const float prominence = bestHps / std::max (meanHps, 1.0e-12f);
    float confidence = std::clamp (0.15f * std::log10 (std::max (prominence, 1.0f))
                                   + 2.0f * bestScore, 0.0f, 1.0f);

    // Spectral energy gate — silence → unvoiced.
    float energy = 0.0f;
    for (int k = minBin; k <= maxBin; ++k)
        energy += magnitude[static_cast<size_t> (k)];
    if (energy < 1.0e-4f)
        confidence = 0.0f;

    const bool voiced = confidence > 0.25f;

    if (voiced)
    {
        if (smoothedHz < 1.0f)
            smoothedHz = bestF0;
        else
        {
            // Octave-aware smooth
            float target = bestF0;
            if (smoothedHz > 1.0f)
            {
                while (target > smoothedHz * 1.5f) target *= 0.5f;
                while (target < smoothedHz * 0.66f) target *= 2.0f;
            }
            constexpr float smooth = 0.35f;
            smoothedHz = (1.0f - smooth) * smoothedHz + smooth * target;
        }

        est.frequencyHz = smoothedHz;
        est.midiNote = NoteUtils::frequencyToMidi (smoothedHz);
        est.confidence = confidence;
        est.voiced = true;
    }
    else
    {
        smoothedHz *= 0.9f;
        if (smoothedHz < 20.0f)
            smoothedHz = 0.0f;
        est = {};
    }

    last = est;
    return est;
}

} // namespace ColorMap
