#include "Music/TargetSetBuilder.h"
#include "Music/NoteUtils.h"

#include <algorithm>

namespace ColorMap
{

int TargetSetBuilder::expandMask (std::uint16_t mask,
                                  int lowMidi,
                                  int highMidi,
                                  TargetNote* outTargets,
                                  int outCapacity,
                                  int writeOffset,
                                  float weight) noexcept
{
    if (outTargets == nullptr || outCapacity <= 0 || mask == 0)
        return writeOffset;

    const int lo = std::clamp (lowMidi, 0, 127);
    const int hi = std::clamp (highMidi, 0, 127);
    int w = writeOffset;

    for (int n = lo; n <= hi && w < outCapacity; ++n)
    {
        const int pc = NoteUtils::midiToPitchClass (n);
        if ((mask & (1u << pc)) == 0)
            continue;

        // Dedup against existing
        bool exists = false;
        for (int i = 0; i < w; ++i)
        {
            if (std::abs (outTargets[i].midiNote - static_cast<float> (n)) < 0.1f)
            {
                exists = true;
                outTargets[i].weight = std::max (outTargets[i].weight, weight);
                break;
            }
        }
        if (exists)
            continue;

        outTargets[w].midiNote = static_cast<float> (n);
        outTargets[w].frequencyHz = NoteUtils::midiToFrequency (static_cast<float> (n));
        outTargets[w].weight = weight;
        ++w;
    }

    return w;
}

int TargetSetBuilder::build (const TargetSourceConfig& config,
                             const MidiNoteSet& midiNotes,
                             TargetNote* outTargets,
                             int outCapacity) noexcept
{
    if (outTargets == nullptr || outCapacity <= 0)
        return 0;

    int count = 0;

    if (config.enableGuiMask && config.guiPitchMask != 0)
        count = expandMask (config.guiPitchMask, config.lowMidi, config.highMidi,
                            outTargets, outCapacity, count, 1.0f);

    if (config.enableScale && config.scalePitchMask != 0)
        count = expandMask (config.scalePitchMask, config.lowMidi, config.highMidi,
                            outTargets, outCapacity, count, 0.85f);

    if (config.enableChord && config.chordPitchMask != 0)
        count = expandMask (config.chordPitchMask, config.lowMidi, config.highMidi,
                            outTargets, outCapacity, count, 0.9f);

    if (config.enableMidi)
    {
        for (int n = 0; n < 128 && count < outCapacity; ++n)
        {
            if (! midiNotes.isActive (n))
                continue;

            bool exists = false;
            for (int i = 0; i < count; ++i)
            {
                if (std::abs (outTargets[i].midiNote - static_cast<float> (n)) < 0.1f)
                {
                    exists = true;
                    outTargets[i].weight = std::max (outTargets[i].weight, 1.0f);
                    break;
                }
            }
            if (exists)
                continue;

            outTargets[count].midiNote = static_cast<float> (n);
            outTargets[count].frequencyHz = NoteUtils::midiToFrequency (static_cast<float> (n));
            outTargets[count].weight = 1.0f;
            ++count;
        }
    }

    return count;
}

} // namespace ColorMap
