#include "Music/NoteUtils.h"
#include <algorithm>

namespace ColorMap
{
namespace NoteUtils
{

void expandPitchClassMask (std::uint16_t mask,
                           int lowMidi,
                           int highMidi,
                           std::vector<int>& outNotes)
{
    outNotes.clear();
    if (mask == 0)
        return;

    const int lo = std::clamp (lowMidi, 0, 127);
    const int hi = std::clamp (highMidi, 0, 127);

    for (int n = lo; n <= hi; ++n)
    {
        const int pc = midiToPitchClass (n);
        if ((mask & (1u << pc)) != 0)
            outNotes.push_back (n);
    }
}

std::uint16_t pitchClassesFromMidiBits (const std::array<std::uint64_t, 2>& bits) noexcept
{
    std::uint16_t mask = 0;
    for (int n = 0; n < 128; ++n)
    {
        const int word = n >> 6;
        const int bit  = n & 63;
        if ((bits[static_cast<size_t> (word)] & (std::uint64_t { 1 } << bit)) != 0)
            mask = static_cast<std::uint16_t> (mask | (1u << midiToPitchClass (n)));
    }
    return mask;
}

} // namespace NoteUtils
} // namespace ColorMap
