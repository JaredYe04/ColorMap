# ColorMap Architecture

## Overview

```text
Input → Gain → dry DelayLine(latency)
              → STFT → SpectralEngine → ISTFT
                         │
         NoiseFloor → Peaks → PitchTracker → HarmonicTracker
         TransientNoiseEstimator
                         │
         TargetSet = GUI∪MIDI∪Scale∪Chord
                         │
         PitchMapper (amount × confidence × transient scale)
                         │
         SpectralResynthesizer (partials; multi-target split; stretch)
                         │
         ColorEngine.processSpectral (tilt / formant / noise)
              → ColorEngine.processTimeDomain (resonators / sat / width)
              → mix(delayedDry, wet) → Out
```

DSP under `Source/DSP` and `Source/Music` stays free of JUCE UI types.

## Target pitch sources (coexistence)

| Source | Control | Notes |
|--------|---------|-------|
| GUI pitch keyboard | `pitchClass0..11` + `enableGuiPitchMask` | **First-class** |
| MIDI | `MidiNoteSet` + `enableMidiTargets` | Absolute MIDI notes |
| Scale | `scaleRoot`/`scaleType` + `enableScaleTargets` | Pitch-class mask |
| Chord | `chordType` + `enableChordTargets` | Pitch-class mask (root shared) |

Active targets = **union** via `TargetSetBuilder`. Pitch-class masks expand to MIDI **36–84** by default.

## SpectralEngine threading

- Audio thread: STFT callbacks → `processFrame` (L) / `applyLastMapping` (R)
- `std::function` callbacks stored once in `prepareToPlay` (no per-block alloc)
- UI reads `AnalysisSnapshot` atomics (+ double-buffered spectrum)

## Latency

STFT reports `fftSize - 1`. Dry path is delayed by the same amount via `DelayLine`. Host sees `setLatencySamples(latency)` (0 if `bypassStft`).

## Mapping policy

- Detect F0 → map in MIDI space toward target field → ratio = mappedHz/detectedHz
- Shift **harmonic partials**; optional split across multiple target F0s with weights
- Harmonic stretch repositions partials as `targetF0 * h^stretchExp`
- Residual spectrum retained scaled by noise preserve
- Transient confidence reduces effective pitch amount
- No targets / low confidence / amount≈0 → identity (or stretch-only) path

## Color Engine

| Stage | Domain | Modules |
|-------|--------|---------|
| Spectral | STFT | Tilt, formant envelope shift (v1), residual/noise blend |
| Time | Post-ISTFT | ResonatorBank (SVF), Saturation (2× OS tanh), Stereo (M/S, lows centered) |

Macros `color` / `character` expand into effective resonance, tilt, formant, stretch, transient without renaming stable IDs.

## No-target mode

When the enabled union yields zero notes:

| Mode | Behavior |
|------|----------|
| Pass Through (default) | No pitch remapping; Color Engine still runs |
| Nearest Scale | Expand current Root+Scale mask as targets |
| Freeze Last | Keep last non-empty target set |

## Visualization

`SpectrumView` reads `AnalysisSnapshot` double-buffered spectrum with sequence consistency check. Paint failures are isolated; DSP path is untouched.
