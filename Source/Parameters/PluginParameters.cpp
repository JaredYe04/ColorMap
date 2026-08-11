#include "Parameters/PluginParameters.h"

#include <memory>
#include <vector>

namespace ColorMap
{

namespace
{
juce::StringArray makeFftSizeLabels()
{
    return { "1024", "2048", "4096", "8192" };
}

juce::StringArray makeScaleTypeLabels()
{
    return { "Major", "Minor", "Dorian", "Mixolydian", "Pentatonic", "Chromatic" };
}

juce::StringArray makeChordTypeLabels()
{
    return { "Major", "Minor", "Sus2", "Sus4", "Maj7", "Min7", "Dom7", "Dim", "Aug" };
}

juce::StringArray makePitchClassLabels()
{
    return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
}

juce::StringArray makeNoTargetModeLabels()
{
    return { "Pass Through", "Nearest Scale", "Freeze Last" };
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout PluginParameters::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto addFloat = [&params] (const char* id, const char* name,
                               float minV, float maxV, float step, float def,
                               const juce::String& unit = {})
    {
        juce::NormalisableRange<float> range (minV, maxV, step);
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    auto addBool = [&params] (const char* id, const char* name, bool def)
    {
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { id, 1 }, name, def));
    };

    auto addChoice = [&params] (const char* id, const char* name,
                                const juce::StringArray& labels, int defIndex)
    {
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { id, 1 }, name, labels, defIndex));
    };

    // --- Gains / mix ---
    addFloat (ParamIDs::inputGain,  "Input Gain",  -24.0f, 24.0f, 0.1f, 0.0f, "dB");
    addFloat (ParamIDs::outputGain, "Output Gain", -24.0f, 24.0f, 0.1f, 0.0f, "dB");
    addFloat (ParamIDs::mix,        "Mix",           0.0f,  1.0f, 0.01f, 1.0f);

    // --- Pitch ---
    addFloat (ParamIDs::pitchAmount, "Pitch Amount", 0.0f, 1.0f, 0.01f, 0.70f);
    addFloat (ParamIDs::attraction,  "Attraction",   0.0f, 1.0f, 0.01f, 0.75f);
    addFloat (ParamIDs::glide,       "Glide",        0.0f, 500.0f, 1.0f, 80.0f, "ms");
    addFloat (ParamIDs::pitchRange,  "Pitch Range",  1.0f, 48.0f, 1.0f, 24.0f, "st");

    // --- Color ---
    addFloat (ParamIDs::color,           "Color",            0.0f, 1.0f, 0.01f, 0.50f);
    addFloat (ParamIDs::character,       "Character",        0.0f, 1.0f, 0.01f, 0.50f);
    addFloat (ParamIDs::resonance,       "Resonance",        0.0f, 1.0f, 0.01f, 0.35f);
    addFloat (ParamIDs::formant,         "Formant",         -1.0f, 1.0f, 0.01f, 0.00f);
    addFloat (ParamIDs::harmonicStretch, "Harmonic Stretch",-1.0f, 1.0f, 0.01f, 0.00f);
    addFloat (ParamIDs::tilt,            "Tilt",            -1.0f, 1.0f, 0.01f, 0.00f);

    // --- Texture ---
    addFloat (ParamIDs::transient, "Transient", 0.0f, 1.0f, 0.01f, 0.50f);
    addFloat (ParamIDs::noise,     "Noise",     0.0f, 1.0f, 0.01f, 0.50f);
    addFloat (ParamIDs::width,     "Width",     0.0f, 1.0f, 0.01f, 0.20f);

    // --- Engine ---
    addChoice (ParamIDs::fftSize, "FFT Size", makeFftSizeLabels(),
               static_cast<int> (FftSizeChoice::Size2048));
    addBool (ParamIDs::bypassStft, "Bypass STFT", false);
    addChoice (ParamIDs::noTargetMode, "No Target Mode", makeNoTargetModeLabels(),
               static_cast<int> (NoTargetModeChoice::PassThrough));

    // --- Target source enables (coexistence model) ---
    addBool (ParamIDs::enableMidiTargets,  "MIDI Targets", true);
    addBool (ParamIDs::enableGuiPitchMask, "GUI Keyboard", true);
    addBool (ParamIDs::enableScaleTargets, "Scale", false);
    addBool (ParamIDs::enableChordTargets, "Chord", false);

    addChoice (ParamIDs::scaleRoot, "Scale Root", makePitchClassLabels(), 0);
    addChoice (ParamIDs::scaleType, "Scale Type", makeScaleTypeLabels(),
               static_cast<int> (ScaleTypeChoice::Major));
    addChoice (ParamIDs::chordType, "Chord Type", makeChordTypeLabels(),
               static_cast<int> (ChordTypeChoice::Major));

    // --- Custom GUI pitch-class keyboard (first-class target source) ---
    // Default: C major triad pitch classes on (C, E, G) so the mask is immediately musical.
    const bool defaultOn[12] = {
        true, false, false, false, true, false,
        false, true, false, false, false, false
    };

    for (int i = 0; i < 12; ++i)
    {
        const juce::String name = juce::String ("Pitch ") + kPitchClassNames[static_cast<size_t> (i)];
        addBool (kPitchClassParamIds[static_cast<size_t> (i)], name.toRawUTF8(), defaultOn[i]);
    }

    return { params.begin(), params.end() };
}

std::uint16_t PluginParameters::readGuiPitchMask (const juce::AudioProcessorValueTreeState& state) noexcept
{
    std::uint16_t mask = 0;
    for (int i = 0; i < 12; ++i)
    {
        if (auto* p = state.getRawParameterValue (kPitchClassParamIds[static_cast<size_t> (i)]))
        {
            if (p->load() >= 0.5f)
                mask = static_cast<std::uint16_t> (mask | (1u << i));
        }
    }
    return mask;
}

bool PluginParameters::isGuiPitchClassEnabled (const juce::AudioProcessorValueTreeState& state, int pc) noexcept
{
    if (pc < 0 || pc > 11)
        return false;

    if (auto* p = state.getRawParameterValue (kPitchClassParamIds[static_cast<size_t> (pc)]))
        return p->load() >= 0.5f;

    return false;
}

} // namespace ColorMap
