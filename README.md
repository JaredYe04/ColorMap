# ColorMap

Polyphonic spectral pitch mapping & color-bass audio effect.

**Stack:** C++20 · JUCE 8.0.6 · CMake · VST3 + Standalone  
**Primary host target:** FL Studio (Windows)  
**Version:** 0.3.0

## Current status

See **[Handoff.md](Handoff.md)** for the live development handoff (required reading before changes).

Priority: **DSP correctness → real-time safety → musical behavior → performance → UI polish**.

## Quick start

### Build (Windows)

Requirements: CMake ≥ 3.22, Visual Studio 2022 **or** VS 2026 Insiders.

```powershell
# First time: fetch JUCE if missing
.\Scripts\fetch-juce.ps1

.\Scripts\build.ps1 -Preset vs2026 -Config Release
.\Scripts\test.ps1 -Preset vs2026
```

### Where is the VST3?

After a successful Release build:

| Artifact | Typical path |
|----------|----------------|
| VST3 (build tree) | `build/vs2026/ColorMap_artefacts/Release/VST3/ColorMap.vst3` |
| VST3 (copied) | `C:\Program Files\Common Files\VST3\ColorMap.vst3` |
| Standalone | `build/vs2026/ColorMap_artefacts/Release/Standalone/ColorMap.exe` |

### Using targets (GUI + MIDI)

1. Open the editor — **Custom target pitch classes** keyboard (C–B) is first-class.
2. Enable sources with **MIDI / GUI Keys / Scale / Chord** toggles (union of enabled sources).
3. Set **Root / Scale / Chord** when using Scale or Chord sources.
4. Hold MIDI notes in the host (or Standalone MIDI) — status shows active notes; keyboard underlines MIDI pitch classes.
5. Raise **Pitch Amount** / **Attraction**; use **Mix** for dry/wet (dry is latency-compensated).
6. **Preset** combo loads Init + factory programs (Clean Pitch Color … Extreme Color).
7. **No Target** mode (default Pass Through) controls behavior when no sources produce notes.

## Features

- STFT analysis + harmonic partial remapping (not bin→nearest-target)
- Target union: GUI keyboard ∪ MIDI ∪ Scale ∪ Chord
- Color Engine (resonance, formant, tilt, stretch, saturation, stereo)
- Spectrum visualization (F0, confidence, target pitch classes)
- Factory presets + APVTS state save/load

## Docs

- [docs/Architecture.md](docs/Architecture.md)
- [docs/DSP.md](docs/DSP.md)
- [docs/Parameters.md](docs/Parameters.md)
- [docs/Testing.md](docs/Testing.md)
- [docs/Roadmap.md](docs/Roadmap.md)

## License

See [LICENSE](LICENSE).
