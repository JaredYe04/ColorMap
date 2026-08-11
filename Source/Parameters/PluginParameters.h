#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cstdint>

namespace ColorMap
{
namespace ParamIDs
{
    // Gains / mix
    inline constexpr const char* inputGain       = "inputGain";
    inline constexpr const char* outputGain      = "outputGain";
    inline constexpr const char* mix             = "mix";

    // Pitch mapping
    inline constexpr const char* pitchAmount     = "pitchAmount";
    inline constexpr const char* attraction      = "attraction";
    inline constexpr const char* glide           = "glide";
    inline constexpr const char* pitchRange      = "pitchRange";

    // Color engine
    inline constexpr const char* color           = "color";
    inline constexpr const char* character       = "character";
    inline constexpr const char* resonance       = "resonance";
    inline constexpr const char* formant         = "formant";
    inline constexpr const char* harmonicStretch = "harmonicStretch";
    inline constexpr const char* tilt            = "tilt";

    // Texture
    inline constexpr const char* transient       = "transient";
    inline constexpr const char* noise           = "noise";
    inline constexpr const char* width           = "width";

    // Engine
    inline constexpr const char* fftSize         = "fftSize";
    inline constexpr const char* bypassStft      = "bypassStft"; // debug: 0=STFT roundtrip path, 1=pure pass-through
    inline constexpr const char* noTargetMode    = "noTargetMode"; // Pass Through / Nearest Scale / Freeze Last

    // Target sources (coexist — each can contribute to the active target set)
    inline constexpr const char* enableMidiTargets   = "enableMidiTargets";
    inline constexpr const char* enableGuiPitchMask  = "enableGuiPitchMask";
    inline constexpr const char* enableScaleTargets  = "enableScaleTargets";
    inline constexpr const char* enableChordTargets  = "enableChordTargets";

    // Musical context for Scale / Chord modes
    inline constexpr const char* scaleRoot       = "scaleRoot";   // 0-11 pitch class
    inline constexpr const char* scaleType       = "scaleType";
    inline constexpr const char* chordType       = "chordType";

    // Custom GUI pitch-class keyboard (C..B) — first-class target source
    inline constexpr const char* pitchClass0     = "pitchClass0";  // C
    inline constexpr const char* pitchClass1     = "pitchClass1";  // C#
    inline constexpr const char* pitchClass2     = "pitchClass2";  // D
    inline constexpr const char* pitchClass3     = "pitchClass3";  // D#
    inline constexpr const char* pitchClass4     = "pitchClass4";  // E
    inline constexpr const char* pitchClass5     = "pitchClass5";  // F
    inline constexpr const char* pitchClass6     = "pitchClass6";  // F#
    inline constexpr const char* pitchClass7     = "pitchClass7";  // G
    inline constexpr const char* pitchClass8     = "pitchClass8";  // G#
    inline constexpr const char* pitchClass9     = "pitchClass9";  // A
    inline constexpr const char* pitchClass10    = "pitchClass10"; // A#
    inline constexpr const char* pitchClass11    = "pitchClass11"; // B
}

/** Stable pitch-class parameter ID table (index 0 = C ... 11 = B). */
inline constexpr std::array<const char*, 12> kPitchClassParamIds {
    ParamIDs::pitchClass0,  ParamIDs::pitchClass1,  ParamIDs::pitchClass2,
    ParamIDs::pitchClass3,  ParamIDs::pitchClass4,  ParamIDs::pitchClass5,
    ParamIDs::pitchClass6,  ParamIDs::pitchClass7,  ParamIDs::pitchClass8,
    ParamIDs::pitchClass9,  ParamIDs::pitchClass10, ParamIDs::pitchClass11
};

inline constexpr std::array<const char*, 12> kPitchClassNames {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

enum class FftSizeChoice : int
{
    Size1024 = 0,
    Size2048,
    Size4096,
    Size8192
};

inline int fftSizeFromChoice (FftSizeChoice choice) noexcept
{
    switch (choice)
    {
        case FftSizeChoice::Size1024: return 1024;
        case FftSizeChoice::Size2048: return 2048;
        case FftSizeChoice::Size4096: return 4096;
        case FftSizeChoice::Size8192: return 8192;
        default:                      return 2048;
    }
}

enum class ScaleTypeChoice : int
{
    Major = 0,
    Minor,
    Dorian,
    Mixolydian,
    Pentatonic,
    Chromatic
};

enum class ChordTypeChoice : int
{
    Major = 0,
    Minor,
    Sus2,
    Sus4,
    Major7,
    Minor7,
    Dominant7,
    Diminished,
    Augmented
};

enum class NoTargetModeChoice : int
{
    PassThrough = 0,
    NearestScale,
    FreezeLast
};

struct PluginParameters
{
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    /** Read the 12 GUI pitch-class toggles into a bit mask (bit0=C ... bit11=B). */
    static std::uint16_t readGuiPitchMask (const juce::AudioProcessorValueTreeState& state) noexcept;

    /** True if pitch-class `pc` (0-11) is enabled in the GUI mask. */
    static bool isGuiPitchClassEnabled (const juce::AudioProcessorValueTreeState& state, int pc) noexcept;
};

} // namespace ColorMap
