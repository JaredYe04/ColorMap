#include "DSP/PitchMapper.h"
#include "Music/NoteUtils.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

void PitchMapper::prepare (double newSampleRate, int newHopSize)
{
    sampleRate = newSampleRate;
    hopSize = std::max (1, newHopSize);
    reset();
}

void PitchMapper::reset() noexcept
{
    smoothedMappedMidi = 0.0f;
    lastMappedMidi = 0.0f;
    lastRatio = 1.0f;
    hasGlideState = false;
}

float PitchMapper::process (const PitchEstimate& pitch,
                            const TargetNote* targets,
                            int targetCount,
                            const PitchMapperParams& params,
                            float& outRatio) noexcept
{
    outRatio = 1.0f;
    lastRatio = 1.0f;

    if (! pitch.voiced || pitch.frequencyHz < 20.0f || targets == nullptr || targetCount <= 0)
    {
        hasGlideState = false;
        lastMappedMidi = pitch.midiNote;
        return pitch.midiNote;
    }

    const float amount = std::clamp (params.amount, 0.0f, 1.0f);
    const float attraction = std::clamp (params.attraction, 0.0f, 1.0f);
    const float conf = std::clamp (pitch.confidence, 0.0f, 1.0f);
    const float effectiveAmount = amount * conf;

    if (effectiveAmount < 0.001f)
    {
        lastMappedMidi = pitch.midiNote;
        return pitch.midiNote;
    }

    const float maxRange = std::max (1.0f, params.pitchRangeSemitones);
    // Sigma shrinks with attraction but stays wide enough that nearby notes retain weight.
    const float sigma = std::max (0.75f, maxRange * (1.05f - 0.85f * attraction));

    float weightedMidi = 0.0f;
    float weightSum = 0.0f;
    float bestWeight = -1.0f;
    float nearestMidi = pitch.midiNote;
    float nearestDist = 1.0e9f;

    for (int i = 0; i < targetCount; ++i)
    {
        const float d = targets[i].midiNote - pitch.midiNote;
        const float ad = std::abs (d);
        if (ad > maxRange)
            continue;

        if (ad < nearestDist)
        {
            nearestDist = ad;
            nearestMidi = targets[i].midiNote;
        }

        const float nd = d / sigma;
        const float w = targets[i].weight * std::exp (-0.5f * nd * nd);
        weightedMidi += w * targets[i].midiNote;
        weightSum += w;
        if (w > bestWeight)
            bestWeight = w;
    }

    if (nearestDist > maxRange || nearestDist > 1.0e8f)
    {
        hasGlideState = false;
        lastMappedMidi = pitch.midiNote;
        return pitch.midiNote;
    }

    float targetMidi = nearestMidi;
    if (weightSum > 1.0e-8f)
    {
        const float blendMidi = weightedMidi / weightSum;
        // Higher attraction → snap toward nearest; lower → soft multi-target blend.
        targetMidi = (1.0f - attraction) * blendMidi + attraction * nearestMidi;
    }

    const float desiredMidi = pitch.midiNote + effectiveAmount * (targetMidi - pitch.midiNote);

    const float glideMs = std::max (0.0f, params.glideMs);
    if (! hasGlideState)
    {
        smoothedMappedMidi = desiredMidi;
        hasGlideState = true;
    }
    else if (glideMs <= 1.0f)
    {
        smoothedMappedMidi = desiredMidi;
    }
    else
    {
        const float hopSec = static_cast<float> (hopSize) / static_cast<float> (sampleRate);
        const float coeff = 1.0f - std::exp (-hopSec * 1000.0f / glideMs);
        smoothedMappedMidi += coeff * (desiredMidi - smoothedMappedMidi);
    }

    lastMappedMidi = smoothedMappedMidi;

    const float mappedHz = NoteUtils::midiToFrequency (smoothedMappedMidi);
    outRatio = mappedHz / std::max (pitch.frequencyHz, 1.0e-6f);
    outRatio = std::clamp (outRatio, 0.25f, 4.0f);
    lastRatio = outRatio;
    return smoothedMappedMidi;
}

} // namespace ColorMap
