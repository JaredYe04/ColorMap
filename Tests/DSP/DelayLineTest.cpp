#include "DSP/DelayLine.h"

#include <cmath>
#include <iostream>
#include <vector>

static int failures = 0;
static void expect (bool c, const char* m)
{
    if (! c) { std::cerr << "FAIL: " << m << "\n"; ++failures; }
    else std::cout << "PASS: " << m << "\n";
}

int main()
{
    constexpr int delay = 128;
    constexpr int n = 512;

    ColorMap::DelayLine dl;
    dl.prepare (2, 2048, n);
    dl.setDelaySamples (delay);

    std::vector<float> in (n), outL (n), outR (n);
    for (int i = 0; i < n; ++i)
        in[static_cast<size_t> (i)] = static_cast<float> (i + 1);

    dl.process (in.data(), outL.data(), 0, n);
    dl.process (in.data(), outR.data(), 1, n);

    // First `delay` outputs should be zeros (cold start)
    float earlyErr = 0.0f;
    for (int i = 0; i < delay; ++i)
        earlyErr += std::abs (outL[static_cast<size_t> (i)]);
    expect (earlyErr < 1.0e-5f, "startup zeros");

    // After delay, out[i] == in[i - delay]
    float err = 0.0f;
    for (int i = delay; i < n; ++i)
        err += std::abs (outL[static_cast<size_t> (i)] - in[static_cast<size_t> (i - delay)]);
    expect (err < 1.0e-4f, "delay matches L");

    err = 0.0f;
    for (int i = delay; i < n; ++i)
        err += std::abs (outR[static_cast<size_t> (i)] - in[static_cast<size_t> (i - delay)]);
    expect (err < 1.0e-4f, "delay matches R independent");

    // Zero delay identity
    ColorMap::DelayLine dl0;
    dl0.prepare (1, 64, n);
    dl0.setDelaySamples (0);
    std::vector<float> out0 (n);
    dl0.process (in.data(), out0.data(), 0, n);
    err = 0.0f;
    for (int i = 0; i < n; ++i)
        err += std::abs (out0[static_cast<size_t> (i)] - in[static_cast<size_t> (i)]);
    expect (err < 1.0e-4f, "zero delay identity");

    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << "All DelayLine tests passed.\n";
    return 0;
}
