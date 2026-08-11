#pragma once

#include "DSP/SpectralTypes.h"

#include <array>
#include <cmath>
#include <vector>

namespace ColorMap
{

struct SpectralFrame; // defined in STFTProcessor.h

struct ColorEngineParams
{
    float color = 0.5f;           // macro 0..1
    float character = 0.5f;       // macro 0..1
    float resonance = 0.35f;      // 0..1
    float formant = 0.0f;         // -1..1
    float harmonicStretch = 0.0f; // -1..1
    float tilt = 0.0f;            // -1..1
    float transient = 0.5f;       // 0..1 preserve
    float noise = 0.5f;           // 0..1 preserve
    float width = 0.2f;           // 0..1
};

/**
 * Spectral-domain color: tilt, formant envelope shift, noise residual blend scale.
 * Called inside STFT callback after pitch remapping.
 */
class SpectralColorProcessor
{
public:
    void prepare (int fftSize, double sampleRate);
    void reset() noexcept;

    void process (SpectralFrame& frame,
                  const ColorEngineParams& params,
                  float transientConfidence,
                  float noiseConfidence) noexcept;

private:
    int numBins = 0;
    double sampleRate = 44100.0;
    float binHz = 1.0f;
    std::vector<float> envelope;
    std::vector<float> shiftedEnv;
    std::vector<float> residual;
};

/** Time-domain complex-resonator-ish bank (state-variable bandpass) on target freqs. */
class ResonatorBank
{
public:
    static constexpr int kMaxResonators = 12;

    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;

    void setTargets (const TargetNote* targets, int count, float resonanceAmount) noexcept;
    void process (float* left, float* right, int numSamples, float mix) noexcept;

private:
    struct Voice
    {
        float f = 0.0f;
        float q = 5.0f;
        float g = 0.0f;
        // SVF state
        float ic1eqL = 0.0f, ic2eqL = 0.0f;
        float ic1eqR = 0.0f, ic2eqR = 0.0f;
        bool active = false;
    };

    double sampleRate = 44100.0;
    std::array<Voice, kMaxResonators> voices {};
};

/** Soft saturator with 2× oversampling (polyphase-ish box + tanh). */
class SaturationProcessor
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;
    void process (float* left, float* right, int numSamples, float drive) noexcept;

private:
    int maxBlock = 0;
    std::vector<float> osL;
    std::vector<float> osR;
};

/** Mid/side width; lows stay centered via one-pole LP on side. */
class StereoProcessor
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    void process (float* left, float* right, int numSamples, float width) noexcept;

private:
    float lpState = 0.0f;
    float lpCoeff = 0.0f;
};

/**
 * Coordinates spectral + time-domain color stages.
 * Color/Character macros expand into internal curves.
 */
class ColorEngine
{
public:
    void prepare (double sampleRate, int fftSize, int maxBlock);
    void reset() noexcept;

    void setParams (const ColorEngineParams& p) noexcept;
    ColorEngineParams getEffectiveParams() const noexcept { return effective; }

    void setResonatorTargets (const TargetNote* targets, int count) noexcept;

    /** Spectral stage (STFT domain). */
    void processSpectral (SpectralFrame& frame, float transientConf, float noiseConf) noexcept;

    /** Time stage after ISTFT. */
    void processTimeDomain (float* left, float* right, int numSamples) noexcept;

    float getLastTransientConfidence() const noexcept { return lastTransient; }

private:
    void expandMacros() noexcept;

    ColorEngineParams raw {};
    ColorEngineParams effective {};

    SpectralColorProcessor spectralColor;
    ResonatorBank resonators;
    SaturationProcessor saturation;
    StereoProcessor stereo;

    float lastTransient = 0.0f;
};

} // namespace ColorMap
