#include "DSP/STFTProcessor.h"
#include "DSP/FFTWrapper.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

static int failures = 0;

static void expect (bool cond, const char* msg)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << msg << "\n";
        ++failures;
    }
    else
    {
        std::cout << "PASS: " << msg << "\n";
    }
}

static double relRmsDiff (const std::vector<float>& a,
                          const std::vector<float>& b,
                          size_t lo,
                          size_t hi)
{
    double e = 0.0, p = 0.0;
    for (size_t i = lo; i < hi; ++i)
    {
        const double d = static_cast<double> (a[i]) - static_cast<double> (b[i]);
        e += d * d;
        p += static_cast<double> (b[i]) * static_cast<double> (b[i]);
    }
    return std::sqrt (e / std::max (1.0e-12, p));
}

static void testFftIdentity()
{
    constexpr int N = 2048;
    ColorMap::FFTWrapper fft;
    fft.prepare (N);

    std::vector<float> buf (static_cast<size_t> (N * 2), 0.0f);
    std::vector<float> orig (static_cast<size_t> (N), 0.0f);
    for (int i = 0; i < N; ++i)
    {
        orig[static_cast<size_t> (i)] = std::sin (2.0f * 3.14159265f * 8.0f * static_cast<float> (i) / static_cast<float> (N));
        buf[static_cast<size_t> (i)] = orig[static_cast<size_t> (i)];
    }

    fft.forward (buf);
    fft.inverse (buf);

    const double r = relRmsDiff (buf, orig, 0, static_cast<size_t> (N));
    std::cout << "FFT identity rel RMS: " << r << "\n";
    expect (r < 1.0e-5, "raw FFT forward/inverse identity");
}

static void testOfflineOla()
{
    constexpr int N = 2048;
    constexpr int hop = 512;
    ColorMap::FFTWrapper fft;
    fft.prepare (N);

    std::vector<float> hann (static_cast<size_t> (N));
    for (int i = 0; i < N; ++i)
        hann[static_cast<size_t> (i)] = 0.5f - 0.5f * std::cos (2.0f * 3.14159265f * static_cast<float> (i) / static_cast<float> (N));

    float cola = 0.0f;
    for (int n = 0; n < hop; ++n)
    {
        float s = 0.0f;
        for (int k = n; k < N; k += hop)
            s += hann[static_cast<size_t> (k)] * hann[static_cast<size_t> (k)];
        cola = std::max (cola, s);
    }

    constexpr int len = 20000;
    std::vector<float> in (static_cast<size_t> (len));
    std::vector<float> out (static_cast<size_t> (len), 0.0f);
    std::vector<float> ola (static_cast<size_t> (N), 0.0f);

    for (int i = 0; i < len; ++i)
        in[static_cast<size_t> (i)] = 0.5f * std::sin (2.0f * 3.14159265f * 220.0f * static_cast<float> (i) / 48000.0f);

    for (int pos = 0; pos + N <= len; pos += hop)
    {
        std::vector<float> work (static_cast<size_t> (N * 2), 0.0f);
        for (int i = 0; i < N; ++i)
            work[static_cast<size_t> (i)] = in[static_cast<size_t> (pos + i)] * hann[static_cast<size_t> (i)];

        fft.forward (work);
        fft.inverse (work);

        for (int i = 0; i < N; ++i)
            ola[static_cast<size_t> (i)] += work[static_cast<size_t> (i)] * hann[static_cast<size_t> (i)] / cola;

        for (int i = 0; i < hop; ++i)
            out[static_cast<size_t> (pos + i)] = ola[static_cast<size_t> (i)];

        std::move (ola.begin() + hop, ola.end(), ola.begin());
        std::fill (ola.end() - hop, ola.end(), 0.0f);
    }

    const double r = relRmsDiff (out, in, static_cast<size_t> (N), static_cast<size_t> (len - N));
    std::cout << "Offline OLA rel RMS: " << r << "\n";
    expect (r < 0.02, "offline Hann OLA roundtrip < 2%");
}

static void testStreaming()
{
    constexpr int fftSize = 2048;
    constexpr int hop = 512;
    constexpr int totalSamples = 48000;
    constexpr int block = 256;

    ColorMap::STFTProcessor stft;
    stft.prepare (48000.0, block, fftSize, hop);

    std::vector<float> input (static_cast<size_t> (totalSamples));
    for (int i = 0; i < totalSamples; ++i)
    {
        const double t = static_cast<double> (i) / 48000.0;
        input[static_cast<size_t> (i)] = static_cast<float> (
            0.35 * std::sin (2.0 * 3.141592653589793 * 221.0 * t)
          + 0.25 * std::sin (2.0 * 3.141592653589793 * 517.0 * t)
          + 0.20 * std::sin (2.0 * 3.141592653589793 * 1301.0 * t));
    }

    auto output = input;
    for (int pos = 0; pos < totalSamples; pos += block)
    {
        const int n = std::min (block, totalSamples - pos);
        stft.process (std::span<float> (output.data() + pos, static_cast<size_t> (n)));
    }

    const int delay = stft.getLatencySamples();
    const size_t lo = static_cast<size_t> (fftSize);
    const size_t hi = static_cast<size_t> (totalSamples - fftSize - delay);

    std::vector<float> aligned (hi - lo);
    std::vector<float> reference (hi - lo);
    for (size_t i = 0; i < aligned.size(); ++i)
    {
        reference[i] = input[lo + i];
        aligned[i] = output[lo + i + static_cast<size_t> (delay)];
    }

    const double rel = relRmsDiff (aligned, reference, 0, aligned.size());
    std::cout << "Streaming latency: " << delay << " steady-state rel RMS: " << rel << "\n";
    expect (rel < 0.02, "streaming STFT steady-state relative RMS < 2%");
    expect (delay == fftSize - 1, "reported latency is fftSize-1");

    ColorMap::STFTProcessor stftImp;
    stftImp.prepare (48000.0, block, fftSize, hop);
    std::vector<float> imp (static_cast<size_t> (totalSamples), 0.0f);
    const int impAt = 3000;
    imp[static_cast<size_t> (impAt)] = 1.0f;
    auto oimp = imp;
    stftImp.process (std::span<float> (oimp.data(), oimp.size()));

    int peak = 0;
    float peakAbs = 0.0f;
    for (int i = 0; i < totalSamples; ++i)
    {
        const float a = std::abs (oimp[static_cast<size_t> (i)]);
        if (a > peakAbs)
        {
            peakAbs = a;
            peak = i;
        }
    }

    const int measured = peak - impAt;
    std::cout << "Impulse peak delay: " << measured << " (reported " << delay << ")\n";
    expect (std::abs (measured - delay) <= 1, "impulse delay matches reported latency");
}

int main()
{
    testFftIdentity();
    testOfflineOla();
    testStreaming();

    if (failures > 0)
    {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All STFT tests passed.\n";
    return 0;
}
