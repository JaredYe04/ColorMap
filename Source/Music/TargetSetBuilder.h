#pragma once

#include "DSP/SpectralTypes.h"
#include "Music/MidiNoteSet.h"

#include <array>
#include <cstdint>

namespace ColorMap
{

struct TargetSourceConfig
{
    bool enableMidi = true;
    bool enableGuiMask = true;
    bool enableScale = false;
    bool enableChord = false;

    std::uint16_t guiPitchMask = 0;
    std::uint16_t scalePitchMask = 0;
    std::uint16_t chordPitchMask = 0;

    int lowMidi = 36;  // C2
    int highMidi = 84; // C6
};

/**
 * Builds the active target note set as the union of enabled sources.
 * Output is a fixed-capacity array — realtime-safe (no heap).
 */
class TargetSetBuilder
{
public:
    int build (const TargetSourceConfig& config,
               const MidiNoteSet& midiNotes,
               TargetNote* outTargets,
               int outCapacity) noexcept;

    /** Expand a pitch-class mask into absolute MIDI notes in [low, high]. */
    static int expandMask (std::uint16_t mask,
                           int lowMidi,
                           int highMidi,
                           TargetNote* outTargets,
                           int outCapacity,
                           int writeOffset,
                           float weight = 1.0f) noexcept;
};

} // namespace ColorMap
