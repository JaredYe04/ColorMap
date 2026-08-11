#pragma once

#include "PluginProcessor.h"
#include "UI/PitchClassKeyboard.h"
#include "UI/SpectrumView.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace ColorMap
{

class ColorMapAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit ColorMapAudioProcessorEditor (ColorMapAudioProcessor&);
    ~ColorMapAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupSlider (juce::Slider& s, const juce::String& name);
    void setupCombo (juce::ComboBox& c, juce::Label& label, const juce::String& text);

    ColorMapAudioProcessor& processor;

    PitchClassKeyboard keyboard;
    SpectrumView spectrumView;

    juce::Slider mixSlider;
    juce::Slider pitchAmountSlider;
    juce::Slider attractionSlider;
    juce::Slider colorSlider;
    juce::Slider resonanceSlider;
    juce::Slider widthSlider;

    juce::ToggleButton enableMidiButton { "MIDI" };
    juce::ToggleButton enableGuiMaskButton { "GUI Keys" };
    juce::ToggleButton enableScaleButton { "Scale" };
    juce::ToggleButton enableChordButton { "Chord" };
    juce::ToggleButton bypassStftButton { "Bypass STFT" };

    juce::ComboBox rootBox;
    juce::ComboBox scaleTypeBox;
    juce::ComboBox chordTypeBox;
    juce::ComboBox noTargetBox;
    juce::ComboBox presetBox;

    juce::Label titleLabel;
    juce::Label keyboardLabel;
    juce::Label targetsLabel;
    juce::Label rootLabel;
    juce::Label scaleLabel;
    juce::Label chordLabel;
    juce::Label noTargetLabel;
    juce::Label presetLabel;
    juce::Label midiStatusLabel;
    juce::Label statusLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> mixAttachment;
    std::unique_ptr<SliderAttachment> pitchAmountAttachment;
    std::unique_ptr<SliderAttachment> attractionAttachment;
    std::unique_ptr<SliderAttachment> colorAttachment;
    std::unique_ptr<SliderAttachment> resonanceAttachment;
    std::unique_ptr<SliderAttachment> widthAttachment;
    std::unique_ptr<ButtonAttachment> enableMidiAttachment;
    std::unique_ptr<ButtonAttachment> enableGuiMaskAttachment;
    std::unique_ptr<ButtonAttachment> enableScaleAttachment;
    std::unique_ptr<ButtonAttachment> enableChordAttachment;
    std::unique_ptr<ButtonAttachment> bypassStftAttachment;
    std::unique_ptr<ComboAttachment> rootAttachment;
    std::unique_ptr<ComboAttachment> scaleTypeAttachment;
    std::unique_ptr<ComboAttachment> chordTypeAttachment;
    std::unique_ptr<ComboAttachment> noTargetAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ColorMapAudioProcessorEditor)
};

} // namespace ColorMap
