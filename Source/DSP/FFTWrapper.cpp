#include "DSP/FFTWrapper.h"
#include <cmath>

namespace ColorMap
{

void FFTWrapper::prepare (int fftSizeToUse)
{
    jassert (fftSizeToUse > 0 && juce::isPowerOfTwo (fftSizeToUse));

    fftSize = fftSizeToUse;
    order = static_cast<int> (std::log2 (static_cast<double> (fftSize)));
    fft = std::make_unique<juce::dsp::FFT> (order);
}

void FFTWrapper::forward (std::span<float> buffer) noexcept
{
    if (fft == nullptr)
        return;

    jassert (static_cast<int> (buffer.size()) >= fftSize * 2);
    fft->performRealOnlyForwardTransform (buffer.data(), true); // non-negative freqs only
}

void FFTWrapper::inverse (std::span<float> buffer) noexcept
{
    if (fft == nullptr)
        return;

    jassert (static_cast<int> (buffer.size()) >= fftSize * 2);
    fft->performRealOnlyInverseTransform (buffer.data());
}

} // namespace ColorMap
