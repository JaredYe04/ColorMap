# ColorMap Parameters

Stable APVTS IDs (do not rename after release):

## Mix / gains

| ID | Type | Default |
|----|------|---------|
| `inputGain` | float dB | 0 |
| `outputGain` | float dB | 0 |
| `mix` | float 0–1 | 1.0 |

## Pitch

| ID | Type | Default |
|----|------|---------|
| `pitchAmount` | float | 0.70 |
| `attraction` | float | 0.75 |
| `glide` | float ms | 80 |
| `pitchRange` | float st | 24 |

## Color / texture

| ID | Default |
|----|---------|
| `color` | 0.50 |
| `character` | 0.50 |
| `resonance` | 0.35 |
| `formant` | 0.00 |
| `harmonicStretch` | 0.00 |
| `tilt` | 0.00 |
| `transient` | 0.50 |
| `noise` | 0.50 |
| `width` | 0.20 |

## Engine

| ID | Notes |
|----|-------|
| `fftSize` | choice 1024/2048/4096/8192 (default 2048) |
| `bypassStft` | bool — pure dry path when true (latency 0) |
| `noTargetMode` | choice: Pass Through (default) / Nearest Scale / Freeze Last |

## Target sources

| ID | Default | Role |
|----|---------|------|
| `enableMidiTargets` | true | MIDI notes contribute |
| `enableGuiPitchMask` | true | GUI C–B mask contributes |
| `enableScaleTargets` | false | Scale mask contributes |
| `enableChordTargets` | false | Chord mask contributes |
| `scaleRoot` | C | pitch class 0–11 |
| `scaleType` | Major | enum |
| `chordType` | Major | enum |
| `pitchClass0`..`pitchClass11` | C,E,G on | GUI keyboard toggles |

Default GUI mask enables **C, E, G** (C major triad pitch classes) so the keyboard is immediately meaningful.

Defaults match spec §87 (FFT 2048, Pitch Amount 70%, Attraction 75%, Glide 80 ms, Color/Character 50%, Resonance 35%, Mix 100%, etc.).

## Factory presets

Host program list (`FactoryPresets`, 11 programs): Init + 10 named factory presets from spec §86. Mirror stubs live under `Presets/`.
