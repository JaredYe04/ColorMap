#include "Music/NoteUtils.h"
#include "Music/Scale.h"
#include "Music/Chord.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

static int failures = 0;

static void expect (bool cond, const char* msg)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << msg << "\n";
        ++failures;
    }
    else
    {
        std::cout << "PASS: " << msg << "\n";
    }
}

int main()
{
    expect (ColorMap::NoteUtils::midiToPitchClass (60) == 0, "MIDI 60 is C");
    expect (ColorMap::NoteUtils::midiToPitchClass (61) == 1, "MIDI 61 is C#");
    expect (std::abs (ColorMap::NoteUtils::midiToFrequency (69.0f) - 440.0f) < 0.01f, "A4=440");

    // C major scale mask: C D E F G A B = bits 0,2,4,5,7,9,11
    const auto cmaj = ColorMap::buildScalePitchMask (0, ColorMap::ScaleType::Major);
    expect (cmaj == static_cast<std::uint16_t> ((1u << 0) | (1u << 2) | (1u << 4)
                                                 | (1u << 5) | (1u << 7) | (1u << 9) | (1u << 11)),
            "C major scale mask");

    // C major chord: C E G
    const auto cchord = ColorMap::buildChordPitchMask (0, ColorMap::ChordType::Major);
    expect (cchord == static_cast<std::uint16_t> ((1u << 0) | (1u << 4) | (1u << 7)),
            "C major chord mask");

    // GUI mask expand
    std::vector<int> notes;
    ColorMap::NoteUtils::expandPitchClassMask (cchord, 48, 72, notes);
    expect (! notes.empty(), "expanded chord notes non-empty");
    for (int n : notes)
        expect ((cchord & (1u << ColorMap::NoteUtils::midiToPitchClass (n))) != 0,
                "expanded note matches mask");

    if (failures > 0)
    {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All NoteUtils tests passed.\n";
    return 0;
}
