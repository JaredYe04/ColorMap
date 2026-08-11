#pragma once

#include "DSP/ColorEngine.h"
#include "DSP/HarmonicTracker.h"
#include "DSP/NoiseFloorEstimator.h"
#include "DSP/PitchMapper.h"
#include "DSP/PitchTracker.h"
#include "DSP/SpectralPeakDetector.h"
#include "DSP/SpectralResynthesizer.h"
#include "DSP/SpectralTypes.h"
#include "DSP/STFTProcessor.h"
#include "DSP/TransientNoiseEstimator.h"
#include "Music/MidiNoteSet.h"
#include "Music/TargetSetBuilder.h"

#include <array>

namespace ColorMap
{

class SpectralEngine
{
public:
    void prepare (double sampleRate, int fftSize, int hopSize);
    void reset() noexcept;

    void setTargetConfig (const TargetSourceConfig& config) noexcept { targetConfig = config; }
    void setMapperParams (const PitchMapperParams& params) noexcept { mapperParams = params; }
    void setColorParams (const ColorEngineParams& params) noexcept;
    void setMappingEnabled (bool enabled) noexcept { mappingEnabled = enabled; }
    void setNoTargetMode (int mode) noexcept { noTargetMode = mode; }

    void processFrame (SpectralFrame& frame, const MidiNoteSet& midiNotes) noexcept;
    void applyLastMapping (SpectralFrame& frame) noexcept;

    /** Time-domain color after ISTFT (resonators / sat / stereo). */
    void processTimeDomainColor (float* left, float* right, int numSamples) noexcept;

    const TargetNote* getLastTargets() const noexcept { return targets.data(); }
    int getLastTargetCount() const noexcept { return lastTargetCount; }

    PitchEstimate getLastPitch() const noexcept { return lastPitch; }
    float getLastMappedMidi() const noexcept { return lastMappedMidi; }
    float getLastRatio() const noexcept { return lastRatio; }
    int getLastPeakCount() const noexcept { return lastPeakCount; }
    float getTransientConfidence() const noexcept { return lastTransient; }
    float getNoiseConfidence() const noexcept { return lastNoise; }

    AnalysisSnapshot& getSnapshot() noexcept { return snapshot; }
    const AnalysisSnapshot& getSnapshot() const noexcept { return snapshot; }

    ColorEngine& getColorEngine() noexcept { return colorEngine; }

private:
    void publishSnapshot (const SpectralFrame& frame) noexcept;
    void runRemap (SpectralFrame& frame) noexcept;
    void resolveTargets (const MidiNoteSet& midiNotes) noexcept;

    NoiseFloorEstimator noiseFloor;
    SpectralPeakDetector peakDetector;
    PitchTracker pitchTracker;
    HarmonicTracker harmonicTracker;
    PitchMapper pitchMapper;
    SpectralResynthesizer resynthesizer;
    TransientNoiseEstimator transientNoise;
    TargetSetBuilder targetBuilder;
    ColorEngine colorEngine;

    TargetSourceConfig targetConfig {};
    PitchMapperParams mapperParams {};
    ColorEngineParams colorParams {};
    bool mappingEnabled = true;
    int noTargetMode = 0; // NoTargetModeChoice

    std::array<SpectralPeak, kMaxSpectralPeaks> peaks {};
    std::array<TargetNote, kMaxTargetNotes> targets {};
    std::array<TargetNote, kMaxTargetNotes> frozenTargets {};
    int lastPeakCount = 0;
    int lastTargetCount = 0;
    int frozenTargetCount = 0;

    PitchEstimate lastPitch {};
    float lastMappedMidi = 0.0f;
    float lastRatio = 1.0f;
    float lastTransient = 0.0f;
    float lastNoise = 0.0f;

    AnalysisSnapshot snapshot {};
    int fftSize = 0;
    double sampleRate = 44100.0;
};

} // namespace ColorMap
