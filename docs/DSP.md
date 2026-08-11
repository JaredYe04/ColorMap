# ColorMap DSP Notes

## STFT (Phase 2)

Hann×Hann, hop N/4, COLA≈1.5, latency `fftSize-1`. Callback may modify `SpectralFrame` mag/phase before IFFT.

## Dry latency

`DelayLine` delays the pre-STFT dry copy by `stft.getLatencySamples()` so Mix is time-aligned. Bypass STFT → delay 0 and host latency 0.

## Analysis (Phase 3)

| Module | Behavior |
|--------|----------|
| `NoiseFloorEstimator` | ~20th percentile magnitude, smoothed |
| `SpectralPeakDetector` | 5-point local max, parabolic bin interp, SNR vs floor |
| `PitchTracker` | HPS (×2..5) + harmonicity score vs peaks; octave candidates; 20–2000 Hz |

## Harmonics (Phase 4)

`HarmonicTracker` assigns peaks to harmonics 1..N of F0 (tolerance ~4% F0), tracks IDs across frames by nearest neighbor.

## Mapping / resynthesis (Phase 5–6)

| Module | Behavior |
|--------|----------|
| `TargetSetBuilder` | Union of enabled GUI/MIDI/Scale/Chord sources |
| `PitchMapper` | Gaussian attraction in semitones + nearest snap; amount×confidence; glide |
| `SpectralResynthesizer` | Carve partials; deposit at ratio and/or `targetHz * h^stretch`; multi-target energy split (≤8); residual × noisePreserve |

**Prohibited as final algorithm:** shifting every FFT bin to nearest target note.

## Transient / noise (Phase 9 pragmatic)

`TransientNoiseEstimator`: spectral flux → transient confidence; flatness-ish → noise confidence. Transient scales down mapping amount; noise param blends residual after carve.

## Color Engine (Phase 7)

| Module | Notes |
|--------|-------|
| Spectral tilt | Log-frequency gain slope from `tilt` |
| Formant (v1) | Smoothed magnitude envelope, shift along bins, reapply |
| ResonatorBank | State-variable bandpass at target freqs; Q capped; mix by resonance |
| Saturation | 2× upsample → tanh soft-clip → downsample (only nonlinear stage) |
| Stereo | M/S width; low shelf kept centered |
| Macros | Color → +resonance/+tilt; Character → +formant/+stretch/+transient |

## Real-time rules

All DSP buffers preallocated in `prepare()`. No heap/mutex/IO in `processBlock` / `processFrame`.
