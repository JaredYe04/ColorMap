#include "Music/Chord.h"
#include "Music/NoteUtils.h"

namespace ColorMap
{

std::uint16_t buildChordPitchMask (int rootPitchClass, ChordType type) noexcept
{
    const int root = NoteUtils::wrapPitchClass (rootPitchClass);
    auto bit = [] (int pc) noexcept -> std::uint16_t
    {
        return static_cast<std::uint16_t> (1u << NoteUtils::wrapPitchClass (pc));
    };

    switch (type)
    {
        case ChordType::Major:      return static_cast<std::uint16_t> (bit (root) | bit (root + 4) | bit (root + 7));
        case ChordType::Minor:      return static_cast<std::uint16_t> (bit (root) | bit (root + 3) | bit (root + 7));
        case ChordType::Sus2:       return static_cast<std::uint16_t> (bit (root) | bit (root + 2) | bit (root + 7));
        case ChordType::Sus4:       return static_cast<std::uint16_t> (bit (root) | bit (root + 5) | bit (root + 7));
        case ChordType::Major7:     return static_cast<std::uint16_t> (bit (root) | bit (root + 4) | bit (root + 7) | bit (root + 11));
        case ChordType::Minor7:     return static_cast<std::uint16_t> (bit (root) | bit (root + 3) | bit (root + 7) | bit (root + 10));
        case ChordType::Dominant7:  return static_cast<std::uint16_t> (bit (root) | bit (root + 4) | bit (root + 7) | bit (root + 10));
        case ChordType::Diminished: return static_cast<std::uint16_t> (bit (root) | bit (root + 3) | bit (root + 6));
        case ChordType::Augmented:  return static_cast<std::uint16_t> (bit (root) | bit (root + 4) | bit (root + 8));
        default:                    return bit (root);
    }
}

void buildChordMidiNotes (int rootPitchClass,
                          ChordType type,
                          int lowMidi,
                          int highMidi,
                          std::vector<int>& outNotes)
{
    NoteUtils::expandPitchClassMask (buildChordPitchMask (rootPitchClass, type),
                                     lowMidi, highMidi, outNotes);
}

} // namespace ColorMap
