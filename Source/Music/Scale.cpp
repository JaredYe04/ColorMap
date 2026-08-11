#include "Music/Scale.h"
#include "Music/NoteUtils.h"
#include <span>

namespace ColorMap
{

namespace
{
constexpr std::uint16_t maskFromIntervals (int root, std::span<const int> intervals) noexcept
{
    std::uint16_t mask = 0;
    for (int iv : intervals)
    {
        const int pc = NoteUtils::wrapPitchClass (root + iv);
        mask = static_cast<std::uint16_t> (mask | (1u << pc));
    }
    return mask;
}
} // namespace

std::uint16_t buildScalePitchMask (int rootPitchClass, ScaleType type) noexcept
{
    const int root = NoteUtils::wrapPitchClass (rootPitchClass);

    switch (type)
    {
        case ScaleType::Major:
        {
            const int iv[] = { 0, 2, 4, 5, 7, 9, 11 };
            return maskFromIntervals (root, std::span<const int> (iv));
        }
        case ScaleType::Minor:
        {
            const int iv[] = { 0, 2, 3, 5, 7, 8, 10 };
            return maskFromIntervals (root, std::span<const int> (iv));
        }
        case ScaleType::Dorian:
        {
            const int iv[] = { 0, 2, 3, 5, 7, 9, 10 };
            return maskFromIntervals (root, std::span<const int> (iv));
        }
        case ScaleType::Mixolydian:
        {
            const int iv[] = { 0, 2, 4, 5, 7, 9, 10 };
            return maskFromIntervals (root, std::span<const int> (iv));
        }
        case ScaleType::Pentatonic:
        {
            const int iv[] = { 0, 2, 4, 7, 9 };
            return maskFromIntervals (root, std::span<const int> (iv));
        }
        case ScaleType::Chromatic:
        default:
            return static_cast<std::uint16_t> (0x0FFFu);
    }
}

void buildScaleMidiNotes (int rootPitchClass,
                          ScaleType type,
                          int lowMidi,
                          int highMidi,
                          std::vector<int>& outNotes)
{
    NoteUtils::expandPitchClassMask (buildScalePitchMask (rootPitchClass, type),
                                     lowMidi, highMidi, outNotes);
}

} // namespace ColorMap
