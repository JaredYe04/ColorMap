#include "UI/PitchClassKeyboard.h"

namespace ColorMap
{

namespace
{
bool isBlackKey (int pitchClass) noexcept
{
    switch (pitchClass)
    {
        case 1: case 3: case 6: case 8: case 10: return true;
        default: return false;
    }
}
} // namespace

PitchClassKeyboard::PitchClassKeyboard (juce::AudioProcessorValueTreeState& state)
{
    for (int i = 0; i < 12; ++i)
    {
        auto& key = keys[static_cast<size_t> (i)];
        key.isBlack = isBlackKey (i);
        key.button.setButtonText (kPitchClassNames[static_cast<size_t> (i)]);
        key.button.setClickingTogglesState (true);
        addAndMakeVisible (key.button);

        key.attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            state, kPitchClassParamIds[static_cast<size_t> (i)], key.button);
    }
}

void PitchClassKeyboard::setMidiHighlightMask (std::uint16_t pitchClassMask) noexcept
{
    if (midiHighlight != pitchClassMask)
    {
        midiHighlight = pitchClassMask;
        repaint();
    }
}

void PitchClassKeyboard::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1c1e));
    g.setColour (juce::Colour (0xff3a3f44));
    g.drawRect (getLocalBounds(), 1);

    // MIDI activity underlines
    for (int i = 0; i < 12; ++i)
    {
        if ((midiHighlight & (1u << i)) != 0)
        {
            auto b = keys[static_cast<size_t> (i)].button.getBounds();
            g.setColour (juce::Colour (0xff4fc3f7));
            g.fillRect (b.getX(), b.getBottom() - 3, b.getWidth(), 3);
        }
    }
}

void PitchClassKeyboard::resized()
{
    // Simple equal-width row of 12 toggles (functional, not polished).
    auto r = getLocalBounds().reduced (4);
    const int w = r.getWidth() / 12;
    for (int i = 0; i < 12; ++i)
    {
        keys[static_cast<size_t> (i)].button.setBounds (r.removeFromLeft (w).reduced (1));
    }
}

} // namespace ColorMap
