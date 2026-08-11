#include "DSP/FFTWrapper.h"
#include "DSP/NoiseFloorEstimator.h"
#include "DSP/PitchTracker.h"
#include "DSP/SpectralPeakDetector.h"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

static int failures = 0;

static void expect (bool cond, const std::string& msg)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << msg << "\n";
        ++failures;
    }
    else
        std::cout << "PASS: " << msg << "\n";
}

static std::vector<float> makeMagnitudeSpectrum (const std::vector<float>& freqs,
                                                 const std::vector<float>& amps,
                                                 int fftSize,
                                                 double sampleRate)
{
    ColorMap::FFTWrapper fft;
    fft.prepare (fftSize);

    std::vector<float> buf (static_cast<size_t> (fftSize * 2), 0.0f);
    for (int n = 0; n < fftSize; ++n)
    {
        float s = 0.0f;
        const double t = static_cast<double> (n) / sampleRate;
        for (size_t i = 0; i < freqs.size(); ++i)
            s += amps[i] * static_cast<float> (std::sin (2.0 * 3.141592653589793 * freqs[i] * t));
        const float w = 0.5f - 0.5f * std::cos (2.0f * 3.14159265f * static_cast<float> (n)
                                               / static_cast<float> (fftSize));
        buf[static_cast<size_t> (n)] = s * w;
    }

    fft.forward (buf);

    const int bins = fftSize / 2 + 1;
    std::vector<float> mag (static_cast<size_t> (bins), 0.0f);
    for (int k = 0; k < bins; ++k)
    {
        const float re = buf[static_cast<size_t> (2 * k)];
        const float im = buf[static_cast<size_t> (2 * k + 1)];
        mag[static_cast<size_t> (k)] = std::sqrt (re * re + im * im);
    }
    return mag;
}

static void testF0 (float expectedHz, const char* label)
{
    constexpr int fftSize = 4096;
    constexpr double sr = 48000.0;

    auto mag = makeMagnitudeSpectrum ({ expectedHz, expectedHz * 2.0f, expectedHz * 3.0f },
                                      { 1.0f, 0.5f, 0.33f },
                                      fftSize, sr);

    ColorMap::NoiseFloorEstimator nf;
    ColorMap::SpectralPeakDetector peaks;
    ColorMap::PitchTracker tracker;
    nf.prepare (static_cast<int> (mag.size()));
    peaks.prepare (fftSize, sr);
    tracker.prepare (fftSize, sr);

    ColorMap::SpectralPeak peakArr[ColorMap::kMaxSpectralPeaks];
    const float floor = nf.estimate (mag);
    const int nPeaks = peaks.detect (mag, floor, 6.0f, peakArr, ColorMap::kMaxSpectralPeaks);

    ColorMap::PitchEstimate est {};
    for (int i = 0; i < 8; ++i)
        est = tracker.process (mag, peakArr, nPeaks);

    const float errRatio = std::abs (est.frequencyHz - expectedHz) / expectedHz;
    std::cout << label << ": detected " << est.frequencyHz << " Hz conf=" << est.confidence
              << " peaks=" << nPeaks << " relErr=" << errRatio << "\n";

    expect (est.voiced, std::string (label) + " voiced");
    expect (errRatio < 0.05f, std::string (label) + " F0 within 5%");
    expect (est.confidence > 0.2f, std::string (label) + " confidence");
}

int main()
{
    testF0 (440.0f, "A4 440");
    testF0 (220.0f, "A3 220");

    if (failures > 0)
    {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "All PitchTracker tests passed.\n";
    return 0;
}
