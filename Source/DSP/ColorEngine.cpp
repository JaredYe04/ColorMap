#include "DSP/ColorEngine.h"
#include "DSP/STFTProcessor.h"
#include "Utils/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

// ---------------------------------------------------------------------------
// SpectralColorProcessor
// ---------------------------------------------------------------------------

void SpectralColorProcessor::prepare (int fftSize, double sr)
{
    sampleRate = sr;
    numBins = fftSize / 2 + 1;
    binHz = static_cast<float> (sr / static_cast<double> (fftSize));
    envelope.assign (static_cast<size_t> (numBins), 0.0f);
    shiftedEnv.assign (static_cast<size_t> (numBins), 0.0f);
    residual.assign (static_cast<size_t> (numBins), 0.0f);
    reset();
}

void SpectralColorProcessor::reset() noexcept
{
    std::fill (envelope.begin(), envelope.end(), 0.0f);
    std::fill (shiftedEnv.begin(), shiftedEnv.end(), 0.0f);
    std::fill (residual.begin(), residual.end(), 0.0f);
}

void SpectralColorProcessor::process (SpectralFrame& frame,
                                      const ColorEngineParams& params,
                                      float transientConfidence,
                                      float noiseConfidence) noexcept
{
    if (static_cast<int> (frame.magnitude.size()) < numBins || numBins < 8)
        return;

    // Smooth spectral envelope (moving geometric mean-ish).
    constexpr int win = 9;
    for (int k = 0; k < numBins; ++k)
    {
        float sum = 0.0f;
        int count = 0;
        for (int d = -win; d <= win; ++d)
        {
            const int j = k + d;
            if (j >= 0 && j < numBins)
            {
                sum += frame.magnitude[static_cast<size_t> (j)];
                ++count;
            }
        }
        envelope[static_cast<size_t> (k)] = sum / static_cast<float> (std::max (1, count));
    }

    // Formant shift: resample envelope along log-ish bin axis.
    const float formant = std::clamp (params.formant, -1.0f, 1.0f);
    const float shiftRatio = std::pow (2.0f, formant * 0.5f); // ±octave/2 max
    for (int k = 0; k < numBins; ++k)
    {
        const float src = static_cast<float> (k) / shiftRatio;
        const int i0 = std::clamp (static_cast<int> (src), 0, numBins - 2);
        const float frac = src - static_cast<float> (i0);
        shiftedEnv[static_cast<size_t> (k)] =
            envelope[static_cast<size_t> (i0)] * (1.0f - frac)
            + envelope[static_cast<size_t> (i0 + 1)] * frac;
    }

    // Spectral tilt
    const float tilt = std::clamp (params.tilt, -1.0f, 1.0f);
    constexpr float fRef = 1000.0f;

    const float noisePreserve = std::clamp (params.noise, 0.0f, 1.0f);
    const float transientPreserve = std::clamp (params.transient, 0.0f, 1.0f);

    // Noise confidence high → treat more of spectrum as residual to preserve.
    const float residualBlend = noisePreserve * std::clamp (noiseConfidence, 0.0f, 1.0f);
    // Transient confidence high → reduce coloration / keep original more.
    const float colorDry = transientPreserve * std::clamp (transientConfidence, 0.0f, 1.0f);

    for (int k = 1; k < numBins; ++k)
    {
        const float f = std::max (binHz, binHz * static_cast<float> (k));
        float tiltGain = std::pow (f / fRef, tilt * 1.5f);
        tiltGain = std::clamp (tiltGain, 0.05f, 20.0f);

        const float mag = frame.magnitude[static_cast<size_t> (k)];
        const float env = std::max (envelope[static_cast<size_t> (k)], 1.0e-9f);
        const float flat = mag / env;
        const float formed = flat * std::max (shiftedEnv[static_cast<size_t> (k)], 0.0f);

        float colored = formed * tiltGain;
        colored = (1.0f - residualBlend) * colored + residualBlend * mag;
        colored = (1.0f - colorDry) * colored + colorDry * mag;

        frame.magnitude[static_cast<size_t> (k)] = std::max (0.0f, colored);
        frame.real[static_cast<size_t> (k)] = frame.magnitude[static_cast<size_t> (k)]
                                            * std::cos (frame.phase[static_cast<size_t> (k)]);
        frame.imag[static_cast<size_t> (k)] = frame.magnitude[static_cast<size_t> (k)]
                                            * std::sin (frame.phase[static_cast<size_t> (k)]);
    }
}

// ---------------------------------------------------------------------------
// ResonatorBank (Chamberlin-ish SVF bandpass)
// ---------------------------------------------------------------------------

void ResonatorBank::prepare (double sr, int /*maxBlock*/)
{
    sampleRate = sr;
    reset();
}

void ResonatorBank::reset() noexcept
{
    for (auto& v : voices)
        v = {};
}

void ResonatorBank::setTargets (const TargetNote* targets, int count, float resonanceAmount) noexcept
{
    const float res = std::clamp (resonanceAmount, 0.0f, 1.0f);
    const float q = 1.5f + res * 18.0f; // capped, stable
    const float gain = res * 0.35f;

    int n = std::min (count, kMaxResonators);
    // Prefer strongest / first targets.
    for (int i = 0; i < kMaxResonators; ++i)
    {
        if (i < n && targets != nullptr && targets[i].frequencyHz > 30.0f
            && targets[i].frequencyHz < sampleRate * 0.45)
        {
            voices[static_cast<size_t> (i)].f = targets[i].frequencyHz;
            voices[static_cast<size_t> (i)].q = q;
            voices[static_cast<size_t> (i)].g = gain * targets[i].weight;
            voices[static_cast<size_t> (i)].active = true;
        }
        else
        {
            voices[static_cast<size_t> (i)].active = false;
            voices[static_cast<size_t> (i)].g = 0.0f;
        }
    }
}

static void svfBandpass (float x, float f, float q, double sr,
                         float& ic1, float& ic2, float& bpOut) noexcept
{
    const float g = std::tan (MathUtils::pi * f / static_cast<float> (sr));
    const float k = 1.0f / std::max (q, 0.5f);
    const float a1 = 1.0f / (1.0f + g * (g + k));
    const float a2 = g * a1;
    const float a3 = g * a2;

    const float v3 = x - ic2;
    const float v1 = a1 * ic1 + a2 * v3;
    const float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.0f * v1 - ic1;
    ic2 = 2.0f * v2 - ic2;
    bpOut = v1 * k; // bandpass-ish
}

void ResonatorBank::process (float* left, float* right, int numSamples, float mix) noexcept
{
    if (left == nullptr || numSamples <= 0)
        return;

    const float wet = std::clamp (mix, 0.0f, 1.0f);
    if (wet < 1.0e-4f)
        return;

    const bool stereo = right != nullptr;

    for (int n = 0; n < numSamples; ++n)
    {
        float sumL = 0.0f;
        float sumR = 0.0f;
        for (auto& v : voices)
        {
            if (! v.active || v.g <= 0.0f)
                continue;
            float bpL = 0.0f, bpR = 0.0f;
            svfBandpass (left[n], v.f, v.q, sampleRate, v.ic1eqL, v.ic2eqL, bpL);
            sumL += bpL * v.g;
            if (stereo)
            {
                svfBandpass (right[n], v.f, v.q, sampleRate, v.ic1eqR, v.ic2eqR, bpR);
                sumR += bpR * v.g;
            }
        }

        left[n] += wet * sumL;
        if (stereo)
            right[n] += wet * sumR;
    }
}

// ---------------------------------------------------------------------------
// SaturationProcessor
// ---------------------------------------------------------------------------

void SaturationProcessor::prepare (double /*sr*/, int maxBlockSize)
{
    maxBlock = std::max (1, maxBlockSize);
    osL.assign (static_cast<size_t> (maxBlock * 2 + 8), 0.0f);
    osR.assign (static_cast<size_t> (maxBlock * 2 + 8), 0.0f);
    reset();
}

void SaturationProcessor::reset() noexcept
{
    std::fill (osL.begin(), osL.end(), 0.0f);
    std::fill (osR.begin(), osR.end(), 0.0f);
}

static float softClip (float x) noexcept
{
    return std::tanh (x);
}

void SaturationProcessor::process (float* left, float* right, int numSamples, float drive) noexcept
{
    if (left == nullptr || numSamples <= 0)
        return;

    const float d = std::clamp (drive, 0.0f, 1.0f);
    if (d < 0.001f)
        return;

    const float gain = 1.0f + d * 4.0f;
    const int n = std::min (numSamples, maxBlock);
    const bool stereo = right != nullptr;

    // 2× upsample (zero-stuff + simple average filter), tanh, downsample.
    for (int i = 0; i < n; ++i)
    {
        osL[static_cast<size_t> (2 * i)] = left[i];
        osL[static_cast<size_t> (2 * i + 1)] = left[i];
        if (stereo)
        {
            osR[static_cast<size_t> (2 * i)] = right[i];
            osR[static_cast<size_t> (2 * i + 1)] = right[i];
        }
    }

    // Light lowpass on OS grid
    float zL = 0.0f, zR = 0.0f;
    constexpr float a = 0.55f;
    for (int i = 0; i < n * 2; ++i)
    {
        zL = zL + a * (osL[static_cast<size_t> (i)] - zL);
        osL[static_cast<size_t> (i)] = softClip (zL * gain) / softClip (gain);
        if (stereo)
        {
            zR = zR + a * (osR[static_cast<size_t> (i)] - zR);
            osR[static_cast<size_t> (i)] = softClip (zR * gain) / softClip (gain);
        }
    }

    for (int i = 0; i < n; ++i)
    {
        left[i] = 0.5f * (osL[static_cast<size_t> (2 * i)] + osL[static_cast<size_t> (2 * i + 1)]);
        if (stereo)
            right[i] = 0.5f * (osR[static_cast<size_t> (2 * i)] + osR[static_cast<size_t> (2 * i + 1)]);
    }
}

// ---------------------------------------------------------------------------
// StereoProcessor
// ---------------------------------------------------------------------------

void StereoProcessor::prepare (double sampleRate)
{
    // ~150 Hz crossover for side low collapse
    const float fc = 150.0f;
    lpCoeff = 1.0f - std::exp (-2.0f * MathUtils::pi * fc / static_cast<float> (sampleRate));
    reset();
}

void StereoProcessor::reset() noexcept
{
    lpState = 0.0f;
}

void StereoProcessor::process (float* left, float* right, int numSamples, float width) noexcept
{
    if (left == nullptr || right == nullptr || numSamples <= 0)
        return;

    const float w = std::clamp (width, 0.0f, 1.0f);
    const float sideGain = w * 1.5f; // 0..1.5

    for (int i = 0; i < numSamples; ++i)
    {
        const float mid = 0.5f * (left[i] + right[i]);
        float side = 0.5f * (left[i] - right[i]);

        lpState += lpCoeff * (side - lpState);
        const float sideHigh = side - lpState; // remove lows from side
        side = sideHigh * sideGain;

        left[i] = mid + side;
        right[i] = mid - side;
    }
}

// ---------------------------------------------------------------------------
// ColorEngine
// ---------------------------------------------------------------------------

void ColorEngine::prepare (double sampleRate, int fftSize, int maxBlock)
{
    spectralColor.prepare (fftSize, sampleRate);
    resonators.prepare (sampleRate, maxBlock);
    saturation.prepare (sampleRate, maxBlock);
    stereo.prepare (sampleRate);
    expandMacros();
    reset();
}

void ColorEngine::reset() noexcept
{
    spectralColor.reset();
    resonators.reset();
    saturation.reset();
    stereo.reset();
    lastTransient = 0.0f;
}

void ColorEngine::setParams (const ColorEngineParams& p) noexcept
{
    raw = p;
    expandMacros();
}

void ColorEngine::expandMacros() noexcept
{
    effective = raw;
    // Color macro: lifts resonance, bright tilt, mild saturation drive via resonance path.
    const float c = std::clamp (raw.color, 0.0f, 1.0f);
    const float ch = std::clamp (raw.character, 0.0f, 1.0f);

    effective.resonance = std::clamp (raw.resonance + 0.35f * c, 0.0f, 1.0f);
    effective.tilt = std::clamp (raw.tilt + 0.25f * (c - 0.5f) * 2.0f, -1.0f, 1.0f);
    // Character: formant + stretch + transient sensitivity
    effective.formant = std::clamp (raw.formant + 0.35f * (ch - 0.5f) * 2.0f, -1.0f, 1.0f);
    effective.harmonicStretch = std::clamp (raw.harmonicStretch + 0.4f * (ch - 0.5f) * 2.0f, -1.0f, 1.0f);
    effective.transient = std::clamp (raw.transient + 0.2f * ch, 0.0f, 1.0f);
}

void ColorEngine::setResonatorTargets (const TargetNote* targets, int count) noexcept
{
    resonators.setTargets (targets, count, effective.resonance);
}

void ColorEngine::processSpectral (SpectralFrame& frame, float transientConf, float noiseConf) noexcept
{
    lastTransient = transientConf;
    spectralColor.process (frame, effective, transientConf, noiseConf);
}

void ColorEngine::processTimeDomain (float* left, float* right, int numSamples) noexcept
{
    const float resMix = effective.resonance;
    resonators.process (left, right, numSamples, resMix);

    // Saturation driven by Color macro primarily
    const float drive = std::clamp (0.15f + 0.85f * effective.color * effective.color, 0.0f, 1.0f);
    saturation.process (left, right, numSamples, drive);

    if (right != nullptr)
        stereo.process (left, right, numSamples, effective.width);
}

} // namespace ColorMap
