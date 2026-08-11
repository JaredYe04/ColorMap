#include "DSP/DelayLine.h"

namespace ColorMap
{

void DelayLine::prepare (int channels, int maxDelaySamples, int /*maxBlockSize*/)
{
    numChannels = std::clamp (channels, 1, kMaxChannels);
    maxDelay = std::max (0, maxDelaySamples);
    capacity = maxDelay + 16;
    buffer.assign (static_cast<size_t> (numChannels * capacity), 0.0f);
    writePos.fill (0);
    delaySamples = 0;
}

void DelayLine::reset() noexcept
{
    std::fill (buffer.begin(), buffer.end(), 0.0f);
    writePos.fill (0);
}

void DelayLine::setDelaySamples (int samples) noexcept
{
    delaySamples = std::clamp (samples, 0, maxDelay);
}

void DelayLine::process (const float* input, float* output, int channel, int numSamples) noexcept
{
    if (input == nullptr || output == nullptr || numSamples <= 0)
        return;
    if (channel < 0 || channel >= numChannels || capacity <= 0)
        return;

    int& w = writePos[static_cast<size_t> (channel)];
    const int base = channel * capacity;

    for (int i = 0; i < numSamples; ++i)
    {
        buffer[static_cast<size_t> (base + w)] = input[i];

        int r = w - delaySamples;
        if (r < 0)
            r += capacity;

        output[i] = buffer[static_cast<size_t> (base + r)];
        w = (w + 1) % capacity;
    }
}

} // namespace ColorMap
