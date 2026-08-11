#pragma once

#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <span>

namespace ColorMap
{

/** Thin wrapper around juce::dsp::FFT. Prepare only from non-realtime threads. */
class FFTWrapper
{
public:
    FFTWrapper() = default;
    ~FFTWrapper() = default;

    FFTWrapper (const FFTWrapper&) = delete;
    FFTWrapper& operator= (const FFTWrapper&) = delete;
    FFTWrapper (FFTWrapper&&) noexcept = default;
    FFTWrapper& operator= (FFTWrapper&&) noexcept = default;

    void prepare (int fftSizeToUse);

    int getFftSize() const noexcept { return fftSize; }
    bool isPrepared() const noexcept { return fft != nullptr; }

    /** Buffer must contain at least 2 * fftSize floats (JUCE real-only layout). */
    void forward (std::span<float> buffer) noexcept;
    void inverse (std::span<float> buffer) noexcept;

private:
    int fftSize = 0;
    int order = 0;
    std::unique_ptr<juce::dsp::FFT> fft;
};

} // namespace ColorMap
