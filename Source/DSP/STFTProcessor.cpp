#include "DSP/STFTProcessor.h"
#include "Utils/MathUtils.h"

#include <algorithm>
#include <cmath>

namespace ColorMap
{

void STFTProcessor::rebuildWindow()
{
    analysisWindow.resize (static_cast<size_t> (fftSize));
    synthesisWindow.resize (static_cast<size_t> (fftSize));

    for (int i = 0; i < fftSize; ++i)
    {
        const float hann = 0.5f - 0.5f * std::cos (MathUtils::twoPi
                                                   * static_cast<float> (i)
                                                   / static_cast<float> (fftSize));
        analysisWindow[static_cast<size_t> (i)] = hann;
        synthesisWindow[static_cast<size_t> (i)] = hann;
    }

    colaGain = 0.0f;
    for (int n = 0; n < hopSize; ++n)
    {
        float sum = 0.0f;
        for (int k = n; k < fftSize; k += hopSize)
        {
            const float w = analysisWindow[static_cast<size_t> (k)];
            sum += w * w;
        }
        colaGain = std::max (colaGain, sum);
    }

    if (colaGain < 1.0e-6f)
        colaGain = 1.0f;
}

void STFTProcessor::prepare (double newSampleRate, int newMaxBlockSize, int newFftSize, int newHopSize)
{
    sampleRate = newSampleRate;
    maxBlockSize = std::max (1, newMaxBlockSize);
    fftSize = newFftSize;
    hopSize = (newHopSize > 0) ? newHopSize : (fftSize / 4);

    jassert (fftSize >= 64);
    jassert (hopSize > 0 && hopSize <= fftSize);
    jassert (fftSize % hopSize == 0);

    fft.prepare (fftSize);
    rebuildWindow();

    // Impulse peak delay measures fftSize - 1 (first output sample index when frame completes).
    latencySamples = fftSize - 1;

    const int outQueueSize = fftSize + maxBlockSize + hopSize + 8;
    inputRing.assign (static_cast<size_t> (fftSize), 0.0f);
    overlapAdd.assign (static_cast<size_t> (fftSize), 0.0f);
    fftWork.assign (static_cast<size_t> (fftSize * 2), 0.0f);
    outputQueue.assign (static_cast<size_t> (outQueueSize), 0.0f);

    const int bins = fftSize / 2 + 1;
    frame.real.assign (static_cast<size_t> (bins), 0.0f);
    frame.imag.assign (static_cast<size_t> (bins), 0.0f);
    frame.magnitude.assign (static_cast<size_t> (bins), 0.0f);
    frame.phase.assign (static_cast<size_t> (bins), 0.0f);

    reset();
    prepared = true;
}

void STFTProcessor::reset() noexcept
{
    std::fill (inputRing.begin(), inputRing.end(), 0.0f);
    std::fill (overlapAdd.begin(), overlapAdd.end(), 0.0f);
    std::fill (fftWork.begin(), fftWork.end(), 0.0f);
    std::fill (outputQueue.begin(), outputQueue.end(), 0.0f);

    ringWritePos = 0;
    samplesSeen = 0;
    outRead = 0;
    outWrite = 0;
    outCount = 0;
}

void STFTProcessor::analyseFrame (const SpectralCallback& spectralCallback) noexcept
{
    std::fill (fftWork.begin(), fftWork.end(), 0.0f);

    // ringWritePos points to the next write = oldest sample.
    for (int i = 0; i < fftSize; ++i)
    {
        const int idx = (ringWritePos + i) % fftSize;
        fftWork[static_cast<size_t> (i)] = inputRing[static_cast<size_t> (idx)]
                                         * analysisWindow[static_cast<size_t> (i)];
    }

    fft.forward (fftWork);

    if (spectralCallback)
    {
        const int half = fftSize / 2;
        for (int k = 0; k <= half; ++k)
        {
            const float re = fftWork[static_cast<size_t> (2 * k)];
            const float im = fftWork[static_cast<size_t> (2 * k + 1)];
            frame.real[static_cast<size_t> (k)] = re;
            frame.imag[static_cast<size_t> (k)] = im;
            frame.magnitude[static_cast<size_t> (k)] = std::sqrt (re * re + im * im);
            frame.phase[static_cast<size_t> (k)] = std::atan2 (im, re);
        }

        spectralCallback (frame);

        std::fill (fftWork.begin(), fftWork.end(), 0.0f);
        for (int k = 0; k <= half; ++k)
        {
            const float mag = frame.magnitude[static_cast<size_t> (k)];
            const float ph  = frame.phase[static_cast<size_t> (k)];
            fftWork[static_cast<size_t> (2 * k)]     = mag * std::cos (ph);
            fftWork[static_cast<size_t> (2 * k + 1)] = mag * std::sin (ph);
        }
    }

    fft.inverse (fftWork);
    synthesiseFrame();
}

void STFTProcessor::synthesiseFrame() noexcept
{
    const float norm = 1.0f / colaGain;
    const int qSize = static_cast<int> (outputQueue.size());

    for (int i = 0; i < fftSize; ++i)
    {
        overlapAdd[static_cast<size_t> (i)] += fftWork[static_cast<size_t> (i)]
                                             * synthesisWindow[static_cast<size_t> (i)]
                                             * norm;
    }

    for (int i = 0; i < hopSize; ++i)
    {
        // Replace the latency placeholder / previous value at the write frontier.
        // Because we pre-primed `latencySamples` zeros, the hop samples corresponding to
        // the frame that just finished should overwrite the slot that is `latencySamples`
        // behind the "live" edge — equivalent to pushing onto the delay line.
        outputQueue[static_cast<size_t> (outWrite)] = overlapAdd[static_cast<size_t> (i)];
        outWrite = (outWrite + 1) % qSize;
        ++outCount;
    }

    std::move (overlapAdd.begin() + hopSize, overlapAdd.end(), overlapAdd.begin());
    std::fill (overlapAdd.end() - hopSize, overlapAdd.end(), 0.0f);
}

void STFTProcessor::process (std::span<float> io, const SpectralCallback& spectralCallback) noexcept
{
    if (! prepared || io.empty())
        return;

    const int qSize = static_cast<int> (outputQueue.size());

    for (float& sample : io)
    {
        inputRing[static_cast<size_t> (ringWritePos)] = sample;
        ringWritePos = (ringWritePos + 1) % fftSize;
        ++samplesSeen;

        if (samplesSeen >= fftSize && ((samplesSeen - fftSize) % hopSize == 0))
            analyseFrame (spectralCallback);

        float out = 0.0f;
        if (outCount > 0)
        {
            out = outputQueue[static_cast<size_t> (outRead)];
            outRead = (outRead + 1) % qSize;
            --outCount;
        }

        sample = out;
    }
}

void STFTProcessor::processChannel (float* data, int numSamples, const SpectralCallback& spectralCallback) noexcept
{
    if (data == nullptr || numSamples <= 0)
        return;
    process (std::span<float> (data, static_cast<size_t> (numSamples)), spectralCallback);
}

} // namespace ColorMap
