#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ColorMap
{

/** Factory program list: Init (0) + 10 named factory presets (1..10). */
struct FactoryPresets
{
    static constexpr int kNumPrograms = 11;

    static juce::String getName (int index);
    static void applyTo (juce::AudioProcessorValueTreeState& apvts, int index);
};

} // namespace ColorMap
