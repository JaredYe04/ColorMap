#pragma once

#include "Parameters/PluginParameters.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>

namespace ColorMap
{

/**
 * 12 pitch-class toggle keys (C–B).
 * Each key binds to APVTS bool pitchClass0..11 — first-class target source.
 */
class PitchClassKeyboard : public juce::Component
{
public:
    PitchClassKeyboard (juce::AudioProcessorValueTreeState& state);
    ~PitchClassKeyboard() override = default;

    void resized() override;
    void paint (juce::Graphics& g) override;

    void setMidiHighlightMask (std::uint16_t pitchClassMask) noexcept;

private:
    struct Key
    {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
        bool isBlack = false;
    };

    std::array<Key, 12> keys;
    std::uint16_t midiHighlight = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchClassKeyboard)
};

} // namespace ColorMap
