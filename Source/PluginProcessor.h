#pragma once

#include "DSP/DelayLine.h"
#include "DSP/SpectralEngine.h"
#include "DSP/STFTProcessor.h"
#include "Music/MidiNoteSet.h"
#include "Parameters/FactoryPresets.h"
#include "Parameters/PluginParameters.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

namespace ColorMap
{

class ColorMapAudioProcessor : public juce::AudioProcessor
{
public:
    ColorMapAudioProcessor();
    ~ColorMapAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ColorMap"; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return FactoryPresets::kNumPrograms; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts; }

    MidiNoteSet& getMidiNoteSet() noexcept { return midiNotes; }
    const MidiNoteSet& getMidiNoteSet() const noexcept { return midiNotes; }

    std::uint16_t loadGuiPitchMaskSnapshot() const noexcept
    {
        return guiPitchMaskSnapshot.load (std::memory_order_relaxed);
    }

    const AnalysisSnapshot& getAnalysisSnapshot() const noexcept { return spectralEngine.getSnapshot(); }
    PitchEstimate getLastPitchEstimate() const noexcept { return spectralEngine.getLastPitch(); }
    float getTransientConfidence() const noexcept { return spectralEngine.getTransientConfidence(); }
    float getNoiseConfidence() const noexcept { return spectralEngine.getNoiseConfidence(); }

private:
    void handleMidi (const juce::MidiBuffer& midi) noexcept;
    void applyGainsAndMix (juce::AudioBuffer<float>& wet,
                           const juce::AudioBuffer<float>& delayedDry,
                           float outGain, float mix) noexcept;
    void updateLatencyFromParams();
    void updateEngineParamsFromAPVTS() noexcept;
    int currentFftSizeFromParam() const noexcept;

    juce::AudioProcessorValueTreeState apvts;

    MidiNoteSet midiNotes;
    STFTProcessor stftL;
    STFTProcessor stftR;
    SpectralEngine spectralEngine;
    DelayLine dryDelay;

    STFTProcessor::SpectralCallback leftSpectralCb;
    STFTProcessor::SpectralCallback rightSpectralCb;

    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> delayedDryBuffer;
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    int preparedFftSize = 0;

    std::atomic<std::uint16_t> guiPitchMaskSnapshot { 0 };
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ColorMapAudioProcessor)
};

} // namespace ColorMap
