# Testing

## Automated

```powershell
.\Scripts\build.ps1          # configure + build + ctest
.\Scripts\test.ps1 -Preset vs2026
```

| Test | Path | Purpose |
|------|------|---------|
| `StftRoundtrip` | `Tests/DSP/StftRoundtripTest.cpp` | STFT↔ISTFT relative RMS |
| `NoteUtils` | `Tests/Unit/NoteUtilsTest.cpp` | pitch-class / scale / chord masks |
| `PitchTracker` | `Tests/DSP/PitchTrackerTest.cpp` | F0 for 440 Hz & 220 Hz sines |
| `HarmonicTracker` | `Tests/DSP/HarmonicTrackerTest.cpp` | 110 Hz harmonic series |
| `PitchMapper` | `Tests/DSP/PitchMapperTest.cpp` | Target union + mapping + multi-target |
| `DelayLine` | `Tests/DSP/DelayLineTest.cpp` | Exact delay / RT buffer |
| `ColorEngine` | `Tests/DSP/ColorEngineTest.cpp` | Macro expand / spectral+time smoke |

## Manual (hosts)

1. Load Standalone or VST3
2. Confirm audio pass-through with `bypassStft=on`
3. Confirm STFT path with Mix=100%, `bypassStft=off` (should sound transparent)
4. Mix=50%: dry and wet should be time-aligned (no slap/comb from latency mismatch)
5. Toggle GUI pitch keys — status line mask / targets update
6. Enable Scale/Chord, change Root — targets update; MIDI status shows held notes
7. Spectrum view shows magnitude + F0 marker when voiced
8. Raise Color / Resonance / Width — audible color path
9. Cycle factory Preset combo / host programs

## Not yet covered

- Host automation roundtrip
- Golden audio hashes
- Documented listening verification of mapping / color
- FL Studio verification
- Profiling / CPU budget
