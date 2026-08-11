#include "Parameters/FactoryPresets.h"
#include "Parameters/PluginParameters.h"

namespace ColorMap
{

namespace
{

struct PresetValues
{
    const char* name = "";
    float pitchAmount = 0.70f;
    float attraction = 0.75f;
    float glide = 80.0f;
    float color = 0.50f;
    float character = 0.50f;
    float resonance = 0.35f;
    float formant = 0.0f;
    float harmonicStretch = 0.0f;
    float tilt = 0.0f;
    float transient = 0.50f;
    float noise = 0.50f;
    float width = 0.20f;
    float mix = 1.0f;
    bool enableMidi = true;
    bool enableGui = true;
    bool enableScale = false;
    bool enableChord = false;
    int scaleRoot = 0;
    int scaleType = 0;
    int chordType = 0;
    // C E G defaults
    bool pc[12] = { true, false, false, false, true, false, false, true, false, false, false, false };
};

const PresetValues& presetAt (int index) noexcept
{
    // 0 = Init / defaults (§87)
    static const PresetValues table[FactoryPresets::kNumPrograms] = {
        { "Init", 0.70f, 0.75f, 80.0f, 0.50f, 0.50f, 0.35f, 0.0f, 0.0f, 0.0f, 0.50f, 0.50f, 0.20f, 1.0f,
          true, true, false, false, 0, 0, 0,
          { true, false, false, false, true, false, false, true, false, false, false, false } },
        { "01 - Clean Pitch Color", 0.65f, 0.70f, 60.0f, 0.40f, 0.40f, 0.25f, 0.0f, 0.0f, 0.0f, 0.55f, 0.55f, 0.15f, 1.0f,
          true, true, false, false, 0, 0, 0,
          { true, false, false, false, true, false, false, true, false, false, false, false } },
        { "02 - Vocal Color", 0.55f, 0.60f, 120.0f, 0.55f, 0.70f, 0.30f, 0.25f, 0.05f, -0.10f, 0.70f, 0.45f, 0.25f, 1.0f,
          true, true, false, false, 0, 0, 0,
          { true, false, true, false, true, false, false, true, false, true, false, false } },
        { "03 - Liquid Bass", 0.80f, 0.85f, 40.0f, 0.60f, 0.45f, 0.55f, -0.15f, -0.20f, -0.25f, 0.40f, 0.35f, 0.10f, 1.0f,
          false, true, false, false, 0, 0, 0,
          { true, false, false, false, false, false, false, true, false, false, false, false } },
        { "04 - Metallic", 0.75f, 0.80f, 30.0f, 0.70f, 0.55f, 0.70f, 0.10f, 0.35f, 0.30f, 0.35f, 0.30f, 0.35f, 1.0f,
          true, true, false, false, 0, 0, 0,
          { true, false, false, false, true, false, false, true, false, false, false, true } },
        { "05 - Watery", 0.50f, 0.55f, 180.0f, 0.45f, 0.65f, 0.40f, 0.40f, -0.30f, -0.15f, 0.60f, 0.70f, 0.45f, 0.95f,
          true, true, false, false, 0, 0, 0,
          { true, false, true, false, false, true, false, true, false, false, false, false } },
        { "06 - Digital Resonator", 0.85f, 0.90f, 20.0f, 0.75f, 0.40f, 0.85f, 0.0f, 0.50f, 0.20f, 0.30f, 0.25f, 0.30f, 1.0f,
          true, true, false, false, 0, 0, 0,
          { true, false, false, false, true, false, false, true, false, false, false, false } },
        { "07 - Dark Color", 0.70f, 0.75f, 90.0f, 0.55f, 0.45f, 0.50f, -0.30f, -0.15f, -0.45f, 0.45f, 0.40f, 0.15f, 1.0f,
          true, true, false, false, 0, 1, 1,
          { true, false, false, true, false, false, false, true, false, false, true, false } },
        { "08 - Bright Color", 0.70f, 0.75f, 50.0f, 0.65f, 0.60f, 0.45f, 0.20f, 0.15f, 0.40f, 0.50f, 0.45f, 0.30f, 1.0f,
          true, true, false, false, 0, 0, 0,
          { true, false, true, false, true, false, true, true, false, true, false, true } },
        { "09 - Chord Machine", 0.90f, 0.85f, 70.0f, 0.50f, 0.50f, 0.40f, 0.0f, 0.0f, 0.0f, 0.50f, 0.50f, 0.20f, 1.0f,
          false, false, false, true, 0, 0, 0,
          { false, false, false, false, false, false, false, false, false, false, false, false } },
        { "10 - Extreme Color", 1.00f, 0.95f, 15.0f, 0.90f, 0.85f, 0.90f, 0.50f, 0.70f, 0.50f, 0.25f, 0.20f, 0.50f, 1.0f,
          true, true, true, false, 0, 4, 0,
          { true, false, false, false, true, false, false, true, false, false, false, false } },
    };

    if (index < 0 || index >= FactoryPresets::kNumPrograms)
        return table[0];
    return table[index];
}

void setFloat (juce::AudioProcessorValueTreeState& apvts, const char* id, float v)
{
    if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

void setBool (juce::AudioProcessorValueTreeState& apvts, const char* id, bool v)
{
    if (auto* p = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (id)))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (v ? 1.0f : 0.0f);
        p->endChangeGesture();
    }
}

void setChoice (juce::AudioProcessorValueTreeState& apvts, const char* id, int index)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
    {
        const float norm = p->convertTo0to1 (static_cast<float> (index));
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
    }
}

} // namespace

juce::String FactoryPresets::getName (int index)
{
    return presetAt (index).name;
}

void FactoryPresets::applyTo (juce::AudioProcessorValueTreeState& apvts, int index)
{
    const auto& p = presetAt (index);
    setFloat (apvts, ParamIDs::pitchAmount, p.pitchAmount);
    setFloat (apvts, ParamIDs::attraction, p.attraction);
    setFloat (apvts, ParamIDs::glide, p.glide);
    setFloat (apvts, ParamIDs::color, p.color);
    setFloat (apvts, ParamIDs::character, p.character);
    setFloat (apvts, ParamIDs::resonance, p.resonance);
    setFloat (apvts, ParamIDs::formant, p.formant);
    setFloat (apvts, ParamIDs::harmonicStretch, p.harmonicStretch);
    setFloat (apvts, ParamIDs::tilt, p.tilt);
    setFloat (apvts, ParamIDs::transient, p.transient);
    setFloat (apvts, ParamIDs::noise, p.noise);
    setFloat (apvts, ParamIDs::width, p.width);
    setFloat (apvts, ParamIDs::mix, p.mix);
    setBool (apvts, ParamIDs::enableMidiTargets, p.enableMidi);
    setBool (apvts, ParamIDs::enableGuiPitchMask, p.enableGui);
    setBool (apvts, ParamIDs::enableScaleTargets, p.enableScale);
    setBool (apvts, ParamIDs::enableChordTargets, p.enableChord);
    setChoice (apvts, ParamIDs::scaleRoot, p.scaleRoot);
    setChoice (apvts, ParamIDs::scaleType, p.scaleType);
    setChoice (apvts, ParamIDs::chordType, p.chordType);
    setChoice (apvts, ParamIDs::noTargetMode, 0); // Pass Through default
    for (int i = 0; i < 12; ++i)
        setBool (apvts, kPitchClassParamIds[static_cast<size_t> (i)], p.pc[i]);
}

} // namespace ColorMap
