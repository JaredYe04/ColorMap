#include "DSP/PitchMapper.h"
#include "Music/MidiNoteSet.h"
#include "Music/TargetSetBuilder.h"
#include "Music/NoteUtils.h"
#include "Music/Scale.h"
#include "Music/Chord.h"

#include <cmath>
#include <iostream>

static int failures = 0;
static void expect (bool c, const char* m)
{
    if (! c) { std::cerr << "FAIL: " << m << "\n"; ++failures; }
    else std::cout << "PASS: " << m << "\n";
}

int main()
{
    // Target union: GUI C/E/G + MIDI note
    ColorMap::TargetSourceConfig cfg;
    cfg.enableGuiMask = true;
    cfg.enableMidi = true;
    cfg.enableScale = false;
    cfg.enableChord = false;
    cfg.guiPitchMask = static_cast<std::uint16_t> ((1u << 0) | (1u << 4) | (1u << 7)); // C E G
    cfg.lowMidi = 48;
    cfg.highMidi = 72;

    ColorMap::MidiNoteSet midi;
    midi.noteOn (64); // E4 absolute

    ColorMap::TargetNote targets[ColorMap::kMaxTargetNotes];
    ColorMap::TargetSetBuilder builder;
    const int n = builder.build (cfg, midi, targets, ColorMap::kMaxTargetNotes);
    std::cout << "Target count: " << n << "\n";
    expect (n >= 3, "union has at least C/E/G classes expanded");

    bool hasE4 = false;
    for (int i = 0; i < n; ++i)
        if (std::abs (targets[i].midiNote - 64.0f) < 0.1f)
            hasE4 = true;
    expect (hasE4, "MIDI E4 present in union");

    // Mapper: pull A4 (69) toward C5 (72) with high amount
    ColorMap::PitchMapper mapper;
    mapper.prepare (48000.0, 512);

    ColorMap::PitchEstimate pitch;
    pitch.frequencyHz = ColorMap::NoteUtils::midiToFrequency (69.0f);
    pitch.midiNote = 69.0f;
    pitch.confidence = 1.0f;
    pitch.voiced = true;

    ColorMap::TargetNote single[1];
    single[0] = { 72.0f, ColorMap::NoteUtils::midiToFrequency (72.0f), 1.0f };

    ColorMap::PitchMapperParams params;
    params.amount = 1.0f;
    params.attraction = 1.0f;
    params.glideMs = 0.0f;

    float ratio = 1.0f;
    // Warm glide state
    for (int i = 0; i < 5; ++i)
        mapper.process (pitch, single, 1, params, ratio);

    const float mapped = mapper.getLastMappedMidi();
    std::cout << "Mapped midi: " << mapped << " ratio: " << ratio << "\n";
    expect (std::abs (mapped - 72.0f) < 0.5f, "maps toward C5");
    expect (ratio > 1.0f, "ratio > 1 when mapping up");

    // No targets → pass through
    float ratio2 = 0.0f;
    mapper.reset();
    mapper.process (pitch, nullptr, 0, params, ratio2);
    expect (std::abs (ratio2 - 1.0f) < 1.0e-5f, "no-target ratio=1");

    // Low confidence reduces displacement
    mapper.reset();
    pitch.confidence = 0.0f;
    float ratio3 = 0.0f;
    mapper.process (pitch, single, 1, params, ratio3);
    expect (std::abs (ratio3 - 1.0f) < 1.0e-5f, "zero confidence no mapping");

    // Scale+chord masks build
    const auto sm = ColorMap::buildScalePitchMask (0, ColorMap::ScaleType::Major);
    const auto cm = ColorMap::buildChordPitchMask (0, ColorMap::ChordType::Major);
    expect ((sm & cm) == cm, "C major chord subset of C major scale");

    // Multi-target: D4 between C4 and E4 should blend/snap into C-E-G field
    mapper.reset();
    pitch.confidence = 1.0f;
    pitch.midiNote = 62.0f; // D4
    pitch.frequencyHz = ColorMap::NoteUtils::midiToFrequency (62.0f);
    ColorMap::TargetNote triad[3] = {
        { 60.f, ColorMap::NoteUtils::midiToFrequency (60.f), 1.f },
        { 64.f, ColorMap::NoteUtils::midiToFrequency (64.f), 1.f },
        { 67.f, ColorMap::NoteUtils::midiToFrequency (67.f), 1.f }
    };
    params.attraction = 0.3f; // blendy
    params.amount = 1.0f;
    float ratio4 = 1.0f;
    for (int i = 0; i < 8; ++i)
        mapper.process (pitch, triad, 3, params, ratio4);
    const float mappedMulti = mapper.getLastMappedMidi();
    std::cout << "Multi-target mapped from D4: " << mappedMulti << "\n";
    expect (mappedMulti > 59.0f && mappedMulti < 68.0f, "multi-target stays in C-E-G neighborhood");
    expect (std::abs (mappedMulti - 62.0f) > 0.2f, "multi-target moves off D4");

    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << "All PitchMapper/TargetSet tests passed.\n";
    return 0;
}
