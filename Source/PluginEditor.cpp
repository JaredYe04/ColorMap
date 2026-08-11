#include "PluginEditor.h"
#include "Music/NoteUtils.h"
#include "Parameters/FactoryPresets.h"

namespace ColorMap
{

void ColorMapAudioProcessorEditor::setupSlider (juce::Slider& s, const juce::String& name)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    s.setName (name);
    addAndMakeVisible (s);
}

void ColorMapAudioProcessorEditor::setupCombo (juce::ComboBox& c, juce::Label& label, const juce::String& text)
{
    label.setText (text, juce::dontSendNotification);
    label.attachToComponent (&c, true);
    label.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (label);
    addAndMakeVisible (c);
}

ColorMapAudioProcessorEditor::ColorMapAudioProcessorEditor (ColorMapAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      keyboard (p.getAPVTS())
{
    setSize (920, 640);

    titleLabel.setText ("COLOR MAP", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleLabel);

    keyboardLabel.setText ("Custom target pitch classes (GUI) — first-class, coexists with MIDI / Scale / Chord",
                           juce::dontSendNotification);
    keyboardLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (keyboardLabel);

    targetsLabel.setText ("Target sources (union)", juce::dontSendNotification);
    addAndMakeVisible (targetsLabel);

    addAndMakeVisible (keyboard);
    spectrumView.setSnapshotSource (&processor.getAnalysisSnapshot());
    addAndMakeVisible (spectrumView);

    setupSlider (mixSlider, "Mix");
    setupSlider (pitchAmountSlider, "Pitch Amount");
    setupSlider (attractionSlider, "Attraction");
    setupSlider (colorSlider, "Color");
    setupSlider (resonanceSlider, "Resonance");
    setupSlider (widthSlider, "Width");

    addAndMakeVisible (enableMidiButton);
    addAndMakeVisible (enableGuiMaskButton);
    addAndMakeVisible (enableScaleButton);
    addAndMakeVisible (enableChordButton);
    addAndMakeVisible (bypassStftButton);

    setupCombo (rootBox, rootLabel, "Root");
    setupCombo (scaleTypeBox, scaleLabel, "Scale");
    setupCombo (chordTypeBox, chordLabel, "Chord");
    setupCombo (noTargetBox, noTargetLabel, "No Target");
    setupCombo (presetBox, presetLabel, "Preset");

    for (int i = 0; i < FactoryPresets::kNumPrograms; ++i)
        presetBox.addItem (FactoryPresets::getName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
            processor.setCurrentProgram (id - 1);
    };

    midiStatusLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (midiStatusLabel);
    addAndMakeVisible (statusLabel);
    statusLabel.setJustificationType (juce::Justification::centredLeft);

    auto& apvts = processor.getAPVTS();
    mixAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::mix, mixSlider);
    pitchAmountAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::pitchAmount, pitchAmountSlider);
    attractionAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::attraction, attractionSlider);
    colorAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::color, colorSlider);
    resonanceAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::resonance, resonanceSlider);
    widthAttachment = std::make_unique<SliderAttachment> (apvts, ParamIDs::width, widthSlider);
    enableMidiAttachment = std::make_unique<ButtonAttachment> (apvts, ParamIDs::enableMidiTargets, enableMidiButton);
    enableGuiMaskAttachment = std::make_unique<ButtonAttachment> (apvts, ParamIDs::enableGuiPitchMask, enableGuiMaskButton);
    enableScaleAttachment = std::make_unique<ButtonAttachment> (apvts, ParamIDs::enableScaleTargets, enableScaleButton);
    enableChordAttachment = std::make_unique<ButtonAttachment> (apvts, ParamIDs::enableChordTargets, enableChordButton);
    bypassStftAttachment = std::make_unique<ButtonAttachment> (apvts, ParamIDs::bypassStft, bypassStftButton);
    rootAttachment = std::make_unique<ComboAttachment> (apvts, ParamIDs::scaleRoot, rootBox);
    scaleTypeAttachment = std::make_unique<ComboAttachment> (apvts, ParamIDs::scaleType, scaleTypeBox);
    chordTypeAttachment = std::make_unique<ComboAttachment> (apvts, ParamIDs::chordType, chordTypeBox);
    noTargetAttachment = std::make_unique<ComboAttachment> (apvts, ParamIDs::noTargetMode, noTargetBox);

    startTimerHz (24);
}

ColorMapAudioProcessorEditor::~ColorMapAudioProcessorEditor()
{
    stopTimer();
}

void ColorMapAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff121416));
    g.setColour (juce::Colour (0xff2a2e33));
    g.fillRect (getLocalBounds().removeFromTop (56));
}

void ColorMapAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto top = r.removeFromTop (40);
    titleLabel.setBounds (top.removeFromLeft (220));
    presetLabel.setBounds (top.removeFromLeft (56));
    presetBox.setBounds (top.removeFromLeft (220).reduced (0, 6));

    r.removeFromTop (4);
    keyboardLabel.setBounds (r.removeFromTop (20));
    keyboard.setBounds (r.removeFromTop (56));
    r.removeFromTop (8);

    targetsLabel.setBounds (r.removeFromTop (18));
    auto toggles = r.removeFromTop (28);
    enableMidiButton.setBounds (toggles.removeFromLeft (80));
    enableGuiMaskButton.setBounds (toggles.removeFromLeft (100));
    enableScaleButton.setBounds (toggles.removeFromLeft (80));
    enableChordButton.setBounds (toggles.removeFromLeft (80));
    bypassStftButton.setBounds (toggles.removeFromLeft (120));
    midiStatusLabel.setBounds (toggles);

    r.removeFromTop (6);
    auto musical = r.removeFromTop (32);
    const int labelW = 70;
    auto placeCombo = [&] (juce::Label&, juce::ComboBox& box, int width)
    {
        musical.removeFromLeft (labelW);
        box.setBounds (musical.removeFromLeft (width).reduced (0, 2));
        musical.removeFromLeft (12);
    };
    placeCombo (rootLabel, rootBox, 72);
    placeCombo (scaleLabel, scaleTypeBox, 120);
    placeCombo (chordLabel, chordTypeBox, 100);
    placeCombo (noTargetLabel, noTargetBox, 130);

    r.removeFromTop (8);
    spectrumView.setBounds (r.removeFromTop (150));
    r.removeFromTop (8);

    auto knobs = r.removeFromTop (130);
    const int kw = knobs.getWidth() / 6;
    mixSlider.setBounds (knobs.removeFromLeft (kw).reduced (6));
    pitchAmountSlider.setBounds (knobs.removeFromLeft (kw).reduced (6));
    attractionSlider.setBounds (knobs.removeFromLeft (kw).reduced (6));
    colorSlider.setBounds (knobs.removeFromLeft (kw).reduced (6));
    resonanceSlider.setBounds (knobs.removeFromLeft (kw).reduced (6));
    widthSlider.setBounds (knobs.reduced (6));

    statusLabel.setBounds (r.removeFromBottom (28));
}

void ColorMapAudioProcessorEditor::timerCallback()
{
    spectrumView.updateFromSnapshot();

    const auto midiBits = processor.getMidiNoteSet().loadAtomicSnapshot();
    const auto pcMask = NoteUtils::pitchClassesFromMidiBits (midiBits);
    keyboard.setMidiHighlightMask (pcMask);

    int midiCount = 0;
    juce::String midiNotes;
    for (int n = 0; n < 128; ++n)
    {
        const int w = n / 64;
        const int b = n % 64;
        if ((midiBits[static_cast<size_t> (w)] & (1ull << b)) != 0)
        {
            ++midiCount;
            if (midiCount <= 8)
            {
                if (midiNotes.isNotEmpty())
                    midiNotes += " ";
                char name[8] {};
                NoteUtils::midiToName (n, name, 8);
                midiNotes += name;
            }
        }
    }

    midiStatusLabel.setText (
        midiCount == 0 ? "MIDI: (none)"
                       : ("MIDI: " + juce::String (midiCount) + "  " + midiNotes
                          + (midiCount > 8 ? " …" : "")),
        juce::dontSendNotification);

    const auto guiMask = processor.loadGuiPitchMaskSnapshot();
    const auto& snap = processor.getAnalysisSnapshot();
    const float hz = snap.pitchHz.load (std::memory_order_relaxed);
    const float conf = snap.confidence.load (std::memory_order_relaxed);
    const float mapped = snap.mappedMidi.load (std::memory_order_relaxed);
    const bool voiced = snap.voicedFlag.load (std::memory_order_relaxed) != 0;
    const auto targets = snap.targetCount.load (std::memory_order_relaxed);

    statusLabel.setText (
        "GUI=0x" + juce::String::toHexString (static_cast<int> (guiMask))
            + "  F0=" + (voiced ? juce::String (hz, 1) + "Hz" : juce::String ("--"))
            + "  conf=" + juce::String (conf, 2)
            + "  map=" + juce::String (mapped, 1)
            + "  tgt=" + juce::String (static_cast<int> (targets))
            + "  tr=" + juce::String (processor.getTransientConfidence(), 2)
            + "  lat=" + juce::String (processor.getLatencySamples())
            + "  " + FactoryPresets::getName (processor.getCurrentProgram()),
        juce::dontSendNotification);

    const int wantId = processor.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != wantId)
        presetBox.setSelectedId (wantId, juce::dontSendNotification);
}

} // namespace ColorMap
