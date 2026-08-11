#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace ColorMap
{

inline constexpr int kMaxSpectralPeaks = 64;
inline constexpr int kMaxHarmonicPartials = 40;
inline constexpr int kMaxTargetNotes = 64;
inline constexpr int kVizSpectrumBins = 128;

struct SpectralPeak
{
    float frequencyHz = 0.0f;
    float magnitude = 0.0f;
    float bin = 0.0f;
    float snrDb = 0.0f;
    bool  valid = false;
};

struct PitchEstimate
{
    float frequencyHz = 0.0f;
    float midiNote = 0.0f;
    float confidence = 0.0f;
    bool  voiced = false;
};

struct HarmonicPartial
{
    int   id = -1;
    float frequencyHz = 0.0f;
    float magnitude = 0.0f;
    float phase = 0.0f;
    int   harmonicIndex = 0;
    int   age = 0;
    bool  active = false;
};

struct TargetNote
{
    float midiNote = 0.0f;
    float frequencyHz = 0.0f;
    float weight = 1.0f;
};

/**
 * Visualization snapshot. Scalars are atomic; spectrum uses double-buffer + sequence.
 * UI reads sequence, copies spectrum from inactive-safe side when even/odd matches.
 */
struct AnalysisSnapshot
{
    std::atomic<float> pitchHz { 0.0f };
    std::atomic<float> pitchMidi { 0.0f };
    std::atomic<float> confidence { 0.0f };
    std::atomic<float> mappedMidi { 0.0f };
    std::atomic<std::uint32_t> peakCount { 0 };
    std::atomic<std::uint32_t> targetCount { 0 };
    std::atomic<std::uint32_t> voicedFlag { 0 };
    std::atomic<std::uint16_t> targetPitchClassMask { 0 };
    std::atomic<float> sampleRateHz { 44100.0f };
    std::atomic<std::uint32_t> sequence { 0 };

    // Double-buffered spectrum (audio writes to (seq+1)&1 then increments; UI reads seq&1).
    std::array<std::array<float, kVizSpectrumBins>, 2> spectrumBuffers {};
};

} // namespace ColorMap
