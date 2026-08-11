#include "DSP/SpectralEngine.h"
#include "Music/NoteUtils.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

namespace
{
std::uint16_t pitchClassMaskFromTargets (const TargetNote* notes, int count) noexcept
{
    std::uint16_t mask = 0;
    for (int i = 0; i < count; ++i)
    {
        const int pc = NoteUtils::midiToPitchClass (static_cast<int> (std::lround (notes[i].midiNote)));
        if (pc >= 0 && pc < 12)
            mask = static_cast<std::uint16_t> (mask | (1u << pc));
    }
    return mask;
}
} // namespace

void SpectralEngine::prepare (double newSampleRate, int newFftSize, int hopSize)
{
    sampleRate = newSampleRate;
    fftSize = newFftSize;

    const int bins = fftSize / 2 + 1;
    noiseFloor.prepare (bins);
    peakDetector.prepare (fftSize, sampleRate);
    pitchTracker.prepare (fftSize, sampleRate);
    harmonicTracker.prepare();
    pitchMapper.prepare (sampleRate, hopSize);
    resynthesizer.prepare (fftSize, sampleRate, hopSize);
    transientNoise.prepare (bins);
    colorEngine.prepare (sampleRate, fftSize, 2048);
    reset();
}

void SpectralEngine::reset() noexcept
{
    noiseFloor.reset();
    peakDetector.reset();
    pitchTracker.reset();
    harmonicTracker.reset();
    pitchMapper.reset();
    resynthesizer.reset();
    transientNoise.reset();
    colorEngine.reset();
    peaks.fill ({});
    targets.fill ({});
    frozenTargets.fill ({});
    lastPeakCount = 0;
    lastTargetCount = 0;
    frozenTargetCount = 0;
    lastPitch = {};
    lastMappedMidi = 0.0f;
    lastRatio = 1.0f;
    lastTransient = 0.0f;
    lastNoise = 0.0f;
}

void SpectralEngine::setColorParams (const ColorEngineParams& params) noexcept
{
    colorParams = params;
    colorEngine.setParams (params);
}

void SpectralEngine::publishSnapshot (const SpectralFrame& frame) noexcept
{
    snapshot.pitchHz.store (lastPitch.frequencyHz, std::memory_order_relaxed);
    snapshot.pitchMidi.store (lastPitch.midiNote, std::memory_order_relaxed);
    snapshot.confidence.store (lastPitch.confidence, std::memory_order_relaxed);
    snapshot.mappedMidi.store (lastMappedMidi, std::memory_order_relaxed);
    snapshot.peakCount.store (static_cast<std::uint32_t> (lastPeakCount), std::memory_order_relaxed);
    snapshot.targetCount.store (static_cast<std::uint32_t> (lastTargetCount), std::memory_order_relaxed);
    snapshot.voicedFlag.store (lastPitch.voiced ? 1u : 0u, std::memory_order_relaxed);
    snapshot.targetPitchClassMask.store (pitchClassMaskFromTargets (targets.data(), lastTargetCount),
                                         std::memory_order_relaxed);
    snapshot.sampleRateHz.store (static_cast<float> (sampleRate), std::memory_order_relaxed);

    const int bins = static_cast<int> (frame.magnitude.size());
    if (bins > 1)
    {
        float maxMag = 1.0e-12f;
        for (int i = 1; i < bins; ++i)
            maxMag = std::max (maxMag, frame.magnitude[static_cast<size_t> (i)]);

        const auto seq = snapshot.sequence.load (std::memory_order_relaxed);
        auto& dest = snapshot.spectrumBuffers[static_cast<size_t> ((seq + 1) & 1u)];
        for (int i = 0; i < kVizSpectrumBins; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (kVizSpectrumBins - 1);
            const int src = std::clamp (1 + static_cast<int> (t * static_cast<float> (bins - 2)), 1, bins - 1);
            dest[static_cast<size_t> (i)] = frame.magnitude[static_cast<size_t> (src)] / maxMag;
        }
    }

    snapshot.sequence.fetch_add (1, std::memory_order_release);
}

void SpectralEngine::runRemap (SpectralFrame& frame) noexcept
{
    // Transient reduces effective mapping.
    const float mapScale = 1.0f - 0.85f * lastTransient * colorParams.transient;

    PitchMapperParams scaled = mapperParams;
    scaled.amount = mapperParams.amount * mapScale;

    float ratio = 1.0f;
    lastMappedMidi = pitchMapper.process (lastPitch, targets.data(), lastTargetCount,
                                          scaled, ratio);
    lastRatio = ratio;

    const bool shouldMap = mappingEnabled
                        && lastPitch.voiced
                        && lastPitch.confidence > 0.2f
                        && lastTargetCount > 0
                        && scaled.amount > 0.001f
                        && (std::abs (ratio - 1.0f) > 0.0005f
                            || lastTargetCount >= 2
                            || std::abs (colorParams.harmonicStretch) > 0.01f);

    if (shouldMap)
    {
        RemapParams rp;
        rp.frequencyRatio = ratio;
        rp.harmonicStretch = colorEngine.getEffectiveParams().harmonicStretch;
        rp.noisePreserve = colorEngine.getEffectiveParams().noise;
        rp.multiTargetCount = lastTargetCount;

        resynthesizer.remappedPartials (frame,
                                        harmonicTracker.getPartials(),
                                        harmonicTracker.getActiveCount(),
                                        targets.data(),
                                        lastTargetCount,
                                        rp);
    }

    colorEngine.setResonatorTargets (targets.data(), lastTargetCount);
    colorEngine.processSpectral (frame, lastTransient, lastNoise);
}

void SpectralEngine::resolveTargets (const MidiNoteSet& midiNotes) noexcept
{
    const int built = targetBuilder.build (targetConfig, midiNotes, targets.data(), kMaxTargetNotes);

    if (built > 0)
    {
        lastTargetCount = built;
        frozenTargetCount = built;
        for (int i = 0; i < built; ++i)
            frozenTargets[static_cast<size_t> (i)] = targets[static_cast<size_t> (i)];
        return;
    }

    // No active targets from enabled sources.
    switch (noTargetMode)
    {
        case 1: // Nearest Scale — use scale mask even if Scale enable is off
        {
            lastTargetCount = TargetSetBuilder::expandMask (targetConfig.scalePitchMask,
                                                            targetConfig.lowMidi,
                                                            targetConfig.highMidi,
                                                            targets.data(),
                                                            kMaxTargetNotes,
                                                            0,
                                                            0.85f);
            break;
        }
        case 2: // Freeze Last Target
        {
            lastTargetCount = frozenTargetCount;
            for (int i = 0; i < frozenTargetCount; ++i)
                targets[static_cast<size_t> (i)] = frozenTargets[static_cast<size_t> (i)];
            break;
        }
        default: // Pass Through
            lastTargetCount = 0;
            break;
    }
}

void SpectralEngine::processFrame (SpectralFrame& frame, const MidiNoteSet& midiNotes) noexcept
{
    const float floorMag = noiseFloor.estimate (frame.magnitude);
    lastPeakCount = peakDetector.detect (frame.magnitude, floorMag, 6.0f,
                                         peaks.data(), kMaxSpectralPeaks);

    lastPitch = pitchTracker.process (frame.magnitude, peaks.data(), lastPeakCount);
    harmonicTracker.process (lastPitch, peaks.data(), lastPeakCount, frame.phase);

    lastTransient = transientNoise.processTransient (frame.magnitude);
    lastNoise = transientNoise.processNoise (frame.magnitude, floorMag);

    resolveTargets (midiNotes);

    runRemap (frame);
    publishSnapshot (frame);
}

void SpectralEngine::applyLastMapping (SpectralFrame& frame) noexcept
{
    // Re-apply last remap decision + spectral color without re-analysis.
    const bool shouldMap = mappingEnabled
                        && lastPitch.voiced
                        && lastPitch.confidence > 0.2f
                        && lastTargetCount > 0
                        && mapperParams.amount > 0.001f;

    if (shouldMap)
    {
        RemapParams rp;
        rp.frequencyRatio = lastRatio;
        rp.harmonicStretch = colorEngine.getEffectiveParams().harmonicStretch;
        rp.noisePreserve = colorEngine.getEffectiveParams().noise;
        rp.multiTargetCount = lastTargetCount;

        resynthesizer.remappedPartials (frame,
                                        harmonicTracker.getPartials(),
                                        harmonicTracker.getActiveCount(),
                                        targets.data(),
                                        lastTargetCount,
                                        rp);
    }

    colorEngine.processSpectral (frame, lastTransient, lastNoise);
}

void SpectralEngine::processTimeDomainColor (float* left, float* right, int numSamples) noexcept
{
    colorEngine.processTimeDomain (left, right, numSamples);
}

} // namespace ColorMap
