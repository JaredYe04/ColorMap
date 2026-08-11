# Changelog

All notable changes to ColorMap are documented here.

## [0.3.0] — 2026-08-11

### Added

- Dry-path `DelayLine` matching STFT latency; host `setLatencySamples` (0 when bypassed)
- Phase 6: multi-target weighted partial energy split + harmonic stretch in SpectralResynthesizer
- Phase 7 ColorEngine: spectral tilt/formant/noise, ResonatorBank, 2× tanh saturation, M/S width
- Color / Character macro expansion into effective internals (stable APVTS IDs)
- Phase 9 pragmatic: TransientNoiseEstimator scales mapping; noise preserve on residual
- Tests: DelayLine, ColorEngine; PitchMapper multi-target coverage
- Phase 8 UI: Root / Scale / Chord selectors, source enable toggles, MIDI status
- Phase 10: SpectrumView (lock-free snapshot), F0 / confidence / target pitch-class chips
- `noTargetMode` (Pass Through default / Nearest Scale / Freeze Last)
- Factory presets (Init + 10 named programs) + `Presets/` stubs
- README quickstart (build, VST3 path, GUI+MIDI usage)

### Changed

- Process chain: delayed dry mix + time-domain color after ISTFT
- Editor status includes transient confidence and reported latency
- Project / plugin version **0.3.0**

## [0.2.0] — 2026-08-11

### Added

- Phase 3: NoiseFloorEstimator, SpectralPeakDetector, PitchTracker, AnalysisSnapshot
- Phase 4: HarmonicTracker (grouping + cross-frame IDs)
- Phase 5: PitchMapper, SpectralResynthesizer, TargetSetBuilder, SpectralEngine
- Target union GUI∪MIDI∪Scale∪Chord driving audible partial remapping
- DSP tests: PitchTracker, HarmonicTracker, PitchMapper
- Editor status line: F0 / confidence / mapped MIDI / peaks / targets

## [0.1.0] — 2026-08-11

### Added

- Phase 0: CMake + JUCE 8.0.6, VST3 + Standalone, build scripts, docs, Handoff.md
- Phase 1: APVTS parameters, MIDI → MidiNoteSet, GUI pitch-class mask, state serialization
- Phase 1: PitchClassKeyboard UI (12 toggles)
- Phase 2: FFTWrapper, STFTProcessor (Hann + OLA), STFT roundtrip DSP test
- Music helpers: NoteUtils, Scale, Chord
