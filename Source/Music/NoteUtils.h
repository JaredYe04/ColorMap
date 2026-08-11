#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace ColorMap
{

/** MIDI / pitch-class helpers (DSP-safe, no allocations in hot helpers). */
namespace NoteUtils
{
    inline constexpr int kPitchClasses = 12;

    inline int wrapPitchClass (int pc) noexcept
    {
        const int m = pc % kPitchClasses;
        return m < 0 ? m + kPitchClasses : m;
    }

    inline int midiToPitchClass (int midiNote) noexcept
    {
        return wrapPitchClass (midiNote);
    }

    inline int midiToOctave (int midiNote) noexcept
    {
        return (midiNote / kPitchClasses) - 1; // MIDI 60 = C4
    }

    /** Short note name e.g. "C4" for MIDI 60. */
    inline const char* pitchClassName (int pc) noexcept
    {
        static constexpr const char* names[12] = {
            "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
        };
        return names[static_cast<size_t> (wrapPitchClass (pc))];
    }

    inline void midiToName (int midiNote, char* out, int outSize) noexcept
    {
        if (out == nullptr || outSize < 4)
            return;
        const int pc = midiToPitchClass (midiNote);
        const int oct = midiToOctave (midiNote);
        // Manual formatting without heap.
        const char* n = pitchClassName (pc);
        int i = 0;
        for (; n[i] != 0 && i < outSize - 3; ++i)
            out[i] = n[i];
        if (oct < 0)
        {
            out[i++] = '-';
            out[i++] = static_cast<char> ('0' + (-oct % 10));
        }
        else
        {
            out[i++] = static_cast<char> ('0' + (oct % 10));
        }
        out[i] = 0;
    }

    /** Equal-tempered frequency for MIDI note number (A4=440). */
    inline float midiToFrequency (float midiNote, float a4 = 440.0f) noexcept
    {
        return a4 * std::pow (2.0f, (midiNote - 69.0f) / 12.0f);
    }

    inline float frequencyToMidi (float hz, float a4 = 440.0f) noexcept
    {
        if (hz <= 0.0f)
            return 0.0f;
        return 69.0f + 12.0f * std::log2 (hz / a4);
    }

    /** Expand a 12-bit pitch-class mask into MIDI notes across [lowMidi, highMidi]. */
    void expandPitchClassMask (std::uint16_t mask,
                               int lowMidi,
                               int highMidi,
                               std::vector<int>& outNotes);

    /** Collect active pitch classes from a MIDI note bit snapshot. */
    std::uint16_t pitchClassesFromMidiBits (const std::array<std::uint64_t, 2>& bits) noexcept;
}

} // namespace ColorMap
