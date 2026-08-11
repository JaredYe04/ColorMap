#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace ColorMap
{

enum class ScaleType : int
{
    Major = 0,
    Minor,
    Dorian,
    Mixolydian,
    Pentatonic,
    Chromatic
};

/** Build a pitch-class mask for root + scale type (bit0=C ... bit11=B). */
std::uint16_t buildScalePitchMask (int rootPitchClass, ScaleType type) noexcept;

/** Expand scale mask into MIDI notes in range (may allocate — call off audio thread or with pre-sized buffer). */
void buildScaleMidiNotes (int rootPitchClass,
                          ScaleType type,
                          int lowMidi,
                          int highMidi,
                          std::vector<int>& outNotes);

} // namespace ColorMap
