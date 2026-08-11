#pragma once

#include "DSP/SpectralTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace ColorMap
{

/**
 * Reads AnalysisSnapshot lock-free spectrum + overlays F0 / confidence / target PCs.
 * Failures are isolated to painting — never touches DSP.
 */
class SpectrumView : public juce::Component
{
public:
    SpectrumView() = default;

    void setSnapshotSource (const AnalysisSnapshot* snap) noexcept { snapshot = snap; }

    void updateFromSnapshot() noexcept;
    void paint (juce::Graphics& g) override;

private:
    const AnalysisSnapshot* snapshot = nullptr;
    std::array<float, kVizSpectrumBins> displaySpectrum {};
    float displayF0Hz = 0.0f;
    float displayConf = 0.0f;
    float displaySr = 44100.0f;
    float displayMappedMidi = 0.0f;
    bool displayVoiced = false;
    std::uint16_t displayTargetMask = 0;
    std::uint32_t displayTargetCount = 0;
    bool hasSpectrum = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumView)
};

} // namespace ColorMap
