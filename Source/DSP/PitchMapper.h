#pragma once

#include "DSP/SpectralTypes.h"

namespace ColorMap
{

struct PitchMapperParams
{
    float amount = 0.7f;      // 0..1 displacement toward target
    float attraction = 0.75f; // field sharpness
    float glideMs = 80.0f;
    float pitchRangeSemitones = 24.0f;
};

/**
 * Maps detected pitch toward the active target set using an attraction field.
 * Amount controls displacement (not dry/wet). Glide in semitone space.
 * Confidence scales effective amount. Multi-target weighted blend supported.
 */
class PitchMapper
{
public:
    void prepare (double sampleRate, int hopSize);
    void reset() noexcept;

    /** Returns mapped MIDI note; also updates ratio = mappedF0 / detectedF0 (1 if inactive). */
    float process (const PitchEstimate& pitch,
                   const TargetNote* targets,
                   int targetCount,
                   const PitchMapperParams& params,
                   float& outRatio) noexcept;

    float getLastMappedMidi() const noexcept { return lastMappedMidi; }
    float getLastRatio() const noexcept { return lastRatio; }

private:
    double sampleRate = 44100.0;
    int hopSize = 512;
    float smoothedMappedMidi = 0.0f;
    float lastMappedMidi = 0.0f;
    float lastRatio = 1.0f;
    bool hasGlideState = false;
};

} // namespace ColorMap
