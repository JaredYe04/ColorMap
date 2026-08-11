#pragma once

#include <algorithm>
#include <array>
#include <vector>

namespace ColorMap
{

/** Multi-channel circular delay. prepare() allocates; process is RT-safe. */
class DelayLine
{
public:
    static constexpr int kMaxChannels = 2;

    void prepare (int numChannels, int maxDelaySamples, int maxBlockSize);
    void reset() noexcept;

    void setDelaySamples (int delaySamples) noexcept;
    int getDelaySamples() const noexcept { return delaySamples; }

    /** Delay one channel: input → output (buffers must not overlap). */
    void process (const float* input, float* output, int channel, int numSamples) noexcept;

private:
    int numChannels = 0;
    int maxDelay = 0;
    int delaySamples = 0;
    int capacity = 0;
    std::array<int, kMaxChannels> writePos {};
    std::vector<float> buffer; // channel-major: ch * capacity + index
};

} // namespace ColorMap
