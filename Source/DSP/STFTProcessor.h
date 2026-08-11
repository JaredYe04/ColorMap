#pragma once

#include "DSP/FFTWrapper.h"

#include <functional>
#include <span>
#include <vector>

namespace ColorMap
{

struct SpectralFrame
{
    std::vector<float> real; // size = fftSize/2 + 1
    std::vector<float> imag;
    std::vector<float> magnitude;
    std::vector<float> phase;
};

/**
 * Streaming STFT with Hann window and overlap-add synthesis.
 *
 * Default: hop = fftSize / 4 (75% overlap). Analysis + synthesis Hann,
 * normalized by measured COLA gain for near-perfect reconstruction.
 *
 * Real-time constraints: prepare() may allocate; process() must not.
 */
class STFTProcessor
{
public:
    using SpectralCallback = std::function<void (SpectralFrame& frame)>;

    STFTProcessor() = default;

    /** Allocate all buffers. Not realtime-safe. */
    void prepare (double sampleRate, int maxBlockSize, int fftSize, int hopSize = 0);

    void reset() noexcept;

    int getFftSize() const noexcept { return fftSize; }
    int getHopSize() const noexcept { return hopSize; }
    int getLatencySamples() const noexcept { return latencySamples; }

    /**
     * Process one channel of audio in-place (or to a separate output span of equal size).
     * If spectralCallback is set, it is invoked once per completed analysis frame
     * before inverse FFT (may modify magnitude/phase — Phase 2 uses identity).
     */
    void process (std::span<float> io, const SpectralCallback& spectralCallback = {}) noexcept;

    /** Multi-channel convenience: processes each channel independently with shared settings. */
    void processChannel (float* data, int numSamples, const SpectralCallback& spectralCallback = {}) noexcept;

    bool isPrepared() const noexcept { return prepared; }

private:
    void rebuildWindow();
    void analyseFrame (const SpectralCallback& spectralCallback) noexcept;
    void synthesiseFrame() noexcept;

    bool prepared = false;
    double sampleRate = 44100.0;
    int fftSize = 0;
    int hopSize = 0;
    int latencySamples = 0;
    int maxBlockSize = 0;

    FFTWrapper fft;

    std::vector<float> analysisWindow;
    std::vector<float> synthesisWindow;
    float colaGain = 1.0f;

    std::vector<float> inputRing;    // fftSize
    std::vector<float> outputQueue;  // circular delay/output queue
    std::vector<float> fftWork;      // 2 * fftSize
    std::vector<float> overlapAdd;   // fftSize

    int ringWritePos = 0;
    int samplesSeen = 0;
    int outRead = 0;
    int outWrite = 0;
    int outCount = 0;

    SpectralFrame frame;
};

} // namespace ColorMap
