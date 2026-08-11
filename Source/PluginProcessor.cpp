#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Music/Chord.h"
#include "Music/Scale.h"
#include "Parameters/FactoryPresets.h"
#include "Utils/MathUtils.h"

namespace ColorMap
{

ColorMapAudioProcessor::ColorMapAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ColorMapParams", PluginParameters::createParameterLayout())
{
}

ColorMapAudioProcessor::~ColorMapAudioProcessor() = default;

void ColorMapAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= FactoryPresets::kNumPrograms)
        return;
    currentProgram = index;
    FactoryPresets::applyTo (apvts, index);
}

const juce::String ColorMapAudioProcessor::getProgramName (int index)
{
    return FactoryPresets::getName (index);
}

void ColorMapAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;

    dryBuffer.setSize (2, samplesPerBlock, false, true, true);
    delayedDryBuffer.setSize (2, samplesPerBlock, false, true, true);

    const int fftSz = currentFftSizeFromParam();
    preparedFftSize = fftSz;
    const int hop = fftSz / 4;

    stftL.prepare (sampleRate, samplesPerBlock, fftSz, hop);
    stftR.prepare (sampleRate, samplesPerBlock, fftSz, hop);
    spectralEngine.prepare (sampleRate, fftSz, hop);

    // Max dry delay covers largest FFT latency (8192 - 1).
    dryDelay.prepare (2, 8192, samplesPerBlock);
    dryDelay.setDelaySamples (stftL.getLatencySamples());

    leftSpectralCb = [this] (SpectralFrame& frame)
    {
        spectralEngine.processFrame (frame, midiNotes);
    };
    rightSpectralCb = [this] (SpectralFrame& frame)
    {
        spectralEngine.applyLastMapping (frame);
    };

    updateLatencyFromParams();
    midiNotes.clear();
}

void ColorMapAudioProcessor::releaseResources()
{
    stftL.reset();
    stftR.reset();
    spectralEngine.reset();
    dryDelay.reset();
}

bool ColorMapAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != mainIn)
        return false;

    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

int ColorMapAudioProcessor::currentFftSizeFromParam() const noexcept
{
    if (auto* p = apvts.getRawParameterValue (ParamIDs::fftSize))
    {
        const int choice = static_cast<int> (p->load());
        return fftSizeFromChoice (static_cast<FftSizeChoice> (choice));
    }
    return 2048;
}

void ColorMapAudioProcessor::updateLatencyFromParams()
{
    bool bypass = false;
    if (auto* p = apvts.getRawParameterValue (ParamIDs::bypassStft))
        bypass = p->load() >= 0.5f;

    const int lat = bypass ? 0 : stftL.getLatencySamples();
    dryDelay.setDelaySamples (lat);
    setLatencySamples (lat);
}

void ColorMapAudioProcessor::updateEngineParamsFromAPVTS() noexcept
{
    TargetSourceConfig cfg;
    cfg.enableMidi = apvts.getRawParameterValue (ParamIDs::enableMidiTargets)->load() >= 0.5f;
    cfg.enableGuiMask = apvts.getRawParameterValue (ParamIDs::enableGuiPitchMask)->load() >= 0.5f;
    cfg.enableScale = apvts.getRawParameterValue (ParamIDs::enableScaleTargets)->load() >= 0.5f;
    cfg.enableChord = apvts.getRawParameterValue (ParamIDs::enableChordTargets)->load() >= 0.5f;
    cfg.guiPitchMask = PluginParameters::readGuiPitchMask (apvts);

    const int root = static_cast<int> (apvts.getRawParameterValue (ParamIDs::scaleRoot)->load());
    const auto scaleType = static_cast<ScaleType> (static_cast<int> (
        apvts.getRawParameterValue (ParamIDs::scaleType)->load()));
    const auto chordType = static_cast<ChordType> (static_cast<int> (
        apvts.getRawParameterValue (ParamIDs::chordType)->load()));

    cfg.scalePitchMask = buildScalePitchMask (root, scaleType);
    cfg.chordPitchMask = buildChordPitchMask (root, chordType);
    cfg.lowMidi = 36;
    cfg.highMidi = 84;
    spectralEngine.setTargetConfig (cfg);

    PitchMapperParams mp;
    mp.amount = apvts.getRawParameterValue (ParamIDs::pitchAmount)->load();
    mp.attraction = apvts.getRawParameterValue (ParamIDs::attraction)->load();
    mp.glideMs = apvts.getRawParameterValue (ParamIDs::glide)->load();
    mp.pitchRangeSemitones = apvts.getRawParameterValue (ParamIDs::pitchRange)->load();
    spectralEngine.setMapperParams (mp);
    spectralEngine.setMappingEnabled (mp.amount > 0.001f);

    const int ntm = static_cast<int> (apvts.getRawParameterValue (ParamIDs::noTargetMode)->load());
    spectralEngine.setNoTargetMode (ntm);

    ColorEngineParams cp;
    cp.color = apvts.getRawParameterValue (ParamIDs::color)->load();
    cp.character = apvts.getRawParameterValue (ParamIDs::character)->load();
    cp.resonance = apvts.getRawParameterValue (ParamIDs::resonance)->load();
    cp.formant = apvts.getRawParameterValue (ParamIDs::formant)->load();
    cp.harmonicStretch = apvts.getRawParameterValue (ParamIDs::harmonicStretch)->load();
    cp.tilt = apvts.getRawParameterValue (ParamIDs::tilt)->load();
    cp.transient = apvts.getRawParameterValue (ParamIDs::transient)->load();
    cp.noise = apvts.getRawParameterValue (ParamIDs::noise)->load();
    cp.width = apvts.getRawParameterValue (ParamIDs::width)->load();
    spectralEngine.setColorParams (cp);
}

void ColorMapAudioProcessor::handleMidi (const juce::MidiBuffer& midi) noexcept
{
    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            midiNotes.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            midiNotes.noteOff (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            midiNotes.clear();
    }
}

void ColorMapAudioProcessor::applyGainsAndMix (juce::AudioBuffer<float>& wet,
                                              const juce::AudioBuffer<float>& delayedDry,
                                              float outGain, float mix) noexcept
{
    const int numCh = wet.getNumChannels();
    const int numSamples = wet.getNumSamples();
    const float wetGain = mix;
    const float dryGain = 1.0f - mix;

    for (int ch = 0; ch < numCh; ++ch)
    {
        auto* w = wet.getWritePointer (ch);
        const auto* d = delayedDry.getReadPointer (juce::jmin (ch, delayedDry.getNumChannels() - 1));
        for (int i = 0; i < numSamples; ++i)
            w[i] = (dryGain * d[i] + wetGain * w[i]) * outGain;
    }
}

void ColorMapAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();

    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, numSamples);

    handleMidi (midi);

    guiPitchMaskSnapshot.store (PluginParameters::readGuiPitchMask (apvts), std::memory_order_relaxed);
    updateEngineParamsFromAPVTS();

    const float inGain = MathUtils::dbToGain (apvts.getRawParameterValue (ParamIDs::inputGain)->load());
    const float outGain = MathUtils::dbToGain (apvts.getRawParameterValue (ParamIDs::outputGain)->load());
    const float mix = MathUtils::clamp (apvts.getRawParameterValue (ParamIDs::mix)->load(), 0.0f, 1.0f);
    const bool bypassStft = apvts.getRawParameterValue (ParamIDs::bypassStft)->load() >= 0.5f;

    buffer.applyGain (inGain);
    dryBuffer.makeCopyOf (buffer, true);

    // Delay dry to match wet latency (0 when bypassed).
    updateLatencyFromParams();
    delayedDryBuffer.setSize (dryBuffer.getNumChannels(), numSamples, false, false, true);
    for (int ch = 0; ch < dryBuffer.getNumChannels(); ++ch)
    {
        dryDelay.process (dryBuffer.getReadPointer (ch),
                          delayedDryBuffer.getWritePointer (ch),
                          ch,
                          numSamples);
    }

    if (! bypassStft)
    {
        if (numCh > 0)
            stftL.processChannel (buffer.getWritePointer (0), numSamples, leftSpectralCb);
        if (numCh > 1)
            stftR.processChannel (buffer.getWritePointer (1), numSamples, rightSpectralCb);

        // Time-domain color on wet
        float* l = numCh > 0 ? buffer.getWritePointer (0) : nullptr;
        float* r = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
        if (l != nullptr)
            spectralEngine.processTimeDomainColor (l, r, numSamples);
    }

    applyGainsAndMix (buffer, delayedDryBuffer, outGain, mix);
}

void ColorMapAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ColorMapAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            stftL.reset();
            stftR.reset();
            spectralEngine.reset();
            dryDelay.reset();
            midiNotes.clear();
            updateLatencyFromParams();
        }
    }
}

juce::AudioProcessorEditor* ColorMapAudioProcessor::createEditor()
{
    return new ColorMapAudioProcessorEditor (*this);
}

} // namespace ColorMap

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ColorMap::ColorMapAudioProcessor();
}
