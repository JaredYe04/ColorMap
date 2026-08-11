# Roadmap

Aligned with the implementation specification phases.

| Phase | Status | Notes |
|-------|--------|-------|
| 0 Foundation | Done | CMake/JUCE/docs/scripts |
| 1 Audio infra | Done | APVTS, MIDI, GUI mask, state |
| 2 STFT | Done | Roundtrip CTest PASS |
| 3 Spectral analysis | Done | Peaks, noise floor, pitch tracker + tests |
| 4 Harmonic tracking | Done | Grouping + partial IDs |
| 5 Basic pitch mapping | Done | Mapper + partial remapper wired |
| 6 Multi-target | Done (v1) | Attraction + weighted multi-F0 energy split (≤8) |
| 7 Color Engine | Done (v1) | Resonators, formant v1, tilt, stretch, sat 2×, M/S; macros |
| 8 Musical system polish | Done (v1) | Root/Scale/Chord UI, source toggles, MIDI status, No Target mode |
| 9 Transient/noise | Done (pragmatic) | Flux transient scales mapping; residual noise blend |
| 10 Visualization | Done (v1) | SpectrumView + F0/conf/target PC chips |
| 11 Optimization | Pending | Profile; safe FFT switch |
| 12 Productization | Partial | Factory presets + README/version; FL validation pending |

Priority: **DSP correctness > RT safety > musical behavior > performance > UI polish**.
