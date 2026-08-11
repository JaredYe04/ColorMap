#pragma once

#include <cstdint>
#include <vector>

namespace ColorMap
{

enum class ChordType : int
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

/** Pitch-class mask for a chord built on root (bit0=C ... bit11=B). */
std::uint16_t buildChordPitchMask (int rootPitchClass, ChordType type) noexcept;

void buildChordMidiNotes (int rootPitchClass,
                          ChordType type,
                          int lowMidi,
                          int highMidi,
                          std::vector<int>& outNotes);

} // namespace ColorMap
