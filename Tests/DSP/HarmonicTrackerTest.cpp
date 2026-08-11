#include "DSP/HarmonicTracker.h"
#include "DSP/NoiseFloorEstimator.h"
#include "DSP/PitchTracker.h"
#include "DSP/SpectralPeakDetector.h"
#include "DSP/FFTWrapper.h"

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
    constexpr int fftSize = 4096;
    constexpr double sr = 48000.0;
    constexpr float f0 = 110.0f;

    ColorMap::FFTWrapper fft;
    fft.prepare (fftSize);
    std::vector<float> buf (static_cast<size_t> (fftSize * 2), 0.0f);
    for (int n = 0; n < fftSize; ++n)
    {
        float s = 0.0f;
        const double t = static_cast<double> (n) / sr;
        for (int h = 1; h <= 8; ++h)
            s += (1.0f / static_cast<float> (h))
               * static_cast<float> (std::sin (2.0 * 3.141592653589793 * f0 * h * t));
        const float w = 0.5f - 0.5f * std::cos (2.0f * 3.14159265f * n / static_cast<float> (fftSize));
        buf[static_cast<size_t> (n)] = s * w;
    }
    fft.forward (buf);
    const int bins = fftSize / 2 + 1;
    std::vector<float> mag (static_cast<size_t> (bins));
    std::vector<float> phase (static_cast<size_t> (bins));
    for (int k = 0; k < bins; ++k)
    {
        const float re = buf[static_cast<size_t> (2 * k)];
        const float im = buf[static_cast<size_t> (2 * k + 1)];
        mag[static_cast<size_t> (k)] = std::sqrt (re * re + im * im);
        phase[static_cast<size_t> (k)] = std::atan2 (im, re);
    }

    ColorMap::NoiseFloorEstimator nf;
    ColorMap::SpectralPeakDetector det;
    ColorMap::PitchTracker tracker;
    ColorMap::HarmonicTracker harm;
    nf.prepare (bins);
    det.prepare (fftSize, sr);
    tracker.prepare (fftSize, sr);
    harm.prepare();

    ColorMap::SpectralPeak peaks[ColorMap::kMaxSpectralPeaks];
    const float floor = nf.estimate (mag);
    const int nPeaks = det.detect (mag, floor, 6.0f, peaks, ColorMap::kMaxSpectralPeaks);

    ColorMap::PitchEstimate est {};
    for (int i = 0; i < 10; ++i)
        est = tracker.process (mag, peaks, nPeaks);

    const int nPart = harm.process (est, peaks, nPeaks, phase);

    std::cout << "F0=" << est.frequencyHz << " partials=" << nPart << " peaks=" << nPeaks << "\n";
    expect (est.voiced, "voiced harmonic series");
    expect (std::abs (est.frequencyHz - f0) / f0 < 0.08f, "F0 ~110 Hz");
    expect (nPart >= 4, "at least 4 harmonic partials tracked");

    // Check partial frequencies near 110,220,330,...
    int matched = 0;
    for (int h = 1; h <= 6; ++h)
    {
        const float target = f0 * static_cast<float> (h);
        for (int i = 0; i < nPart; ++i)
        {
            const auto& p = harm.getPartials()[i];
            if (p.active && std::abs (p.frequencyHz - target) < 15.0f)
            {
                ++matched;
                break;
            }
        }
    }
    std::cout << "Matched harmonics: " << matched << "\n";
    expect (matched >= 4, "matched >=4 harmonics of 110 series");

    // Stability across frames
    const int id0 = harm.getPartials()[0].id;
    harm.process (est, peaks, nPeaks, phase);
    expect (harm.getPartials()[0].id == id0 || harm.getActiveCount() == 0,
            "partial id stable or empty");

    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << "All HarmonicTracker tests passed.\n";
    return 0;
}
