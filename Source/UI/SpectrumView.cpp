#include "UI/SpectrumView.h"
#include "Parameters/PluginParameters.h"

#include <cmath>

namespace ColorMap
{

void SpectrumView::updateFromSnapshot() noexcept
{
    if (snapshot == nullptr)
        return;

    try
    {
        const auto s1 = snapshot->sequence.load (std::memory_order_acquire);
        const auto& buf = snapshot->spectrumBuffers[static_cast<size_t> (s1 & 1u)];
        std::array<float, kVizSpectrumBins> tmp {};
        for (int i = 0; i < kVizSpectrumBins; ++i)
            tmp[static_cast<size_t> (i)] = buf[static_cast<size_t> (i)];

        const auto s2 = snapshot->sequence.load (std::memory_order_acquire);
        if (s1 != s2)
            return; // torn read — skip frame

        displaySpectrum = tmp;
        hasSpectrum = true;
        displayF0Hz = snapshot->pitchHz.load (std::memory_order_relaxed);
        displayConf = snapshot->confidence.load (std::memory_order_relaxed);
        displaySr = snapshot->sampleRateHz.load (std::memory_order_relaxed);
        displayMappedMidi = snapshot->mappedMidi.load (std::memory_order_relaxed);
        displayVoiced = snapshot->voicedFlag.load (std::memory_order_relaxed) != 0;
        displayTargetMask = snapshot->targetPitchClassMask.load (std::memory_order_relaxed);
        displayTargetCount = snapshot->targetCount.load (std::memory_order_relaxed);
        repaint();
    }
    catch (...)
    {
        // Visualization must never propagate into DSP / editor crash path.
    }
}

void SpectrumView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0e1012));
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (juce::Colour (0xff2a3036));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    auto plot = bounds.reduced (8.0f, 22.0f);
    plot.removeFromBottom (18.0f);

    // Spectrum bars
    if (hasSpectrum && plot.getWidth() > 1.0f)
    {
        const float barW = plot.getWidth() / static_cast<float> (kVizSpectrumBins);
        for (int i = 0; i < kVizSpectrumBins; ++i)
        {
            const float m = std::clamp (displaySpectrum[static_cast<size_t> (i)], 0.0f, 1.0f);
            const float h = m * plot.getHeight();
            g.setColour (juce::Colour (0xff3d8bfd).withAlpha (0.55f + 0.35f * m));
            g.fillRect (plot.getX() + static_cast<float> (i) * barW,
                        plot.getBottom() - h,
                        std::max (1.0f, barW - 0.5f),
                        h);
        }
    }

    // F0 marker (linear 0..Nyquist across plot)
    if (displayVoiced && displayF0Hz > 20.0f && displaySr > 0.0f)
    {
        const float nyquist = 0.5f * displaySr;
        const float xNorm = std::clamp (displayF0Hz / nyquist, 0.0f, 1.0f);
        const float x = plot.getX() + xNorm * plot.getWidth();
        g.setColour (juce::Colour (0xffffc857));
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 1.5f);
    }

    // Confidence bar (top strip)
    {
        auto confStrip = bounds.reduced (8.0f, 4.0f).removeFromTop (10.0f);
        g.setColour (juce::Colour (0xff1c2228));
        g.fillRoundedRectangle (confStrip, 2.0f);
        g.setColour (juce::Colour (0xff6bcB6f));
        g.fillRoundedRectangle (confStrip.withWidth (confStrip.getWidth()
                                                     * std::clamp (displayConf, 0.0f, 1.0f)),
                                2.0f);
    }

    // Target pitch-class chips
    {
        auto chipRow = bounds.reduced (8.0f).removeFromBottom (16.0f);
        const float chipW = chipRow.getWidth() / 12.0f;
        for (int i = 0; i < 12; ++i)
        {
            const bool on = (displayTargetMask & (1u << i)) != 0;
            auto c = chipRow.removeFromLeft (chipW).reduced (1.0f, 2.0f);
            g.setColour (on ? juce::Colour (0xffe07a5f) : juce::Colour (0xff1a1e22));
            g.fillRoundedRectangle (c, 2.0f);
            g.setColour (on ? juce::Colours::white : juce::Colour (0xff66707a));
            g.setFont (10.0f);
            g.drawText (kPitchClassNames[static_cast<size_t> (i)], c, juce::Justification::centred);
        }
    }

    // Caption
    juce::String caption = "Spectrum";
    if (displayVoiced)
        caption += "  F0 " + juce::String (displayF0Hz, 1) + " Hz  conf "
                   + juce::String (displayConf, 2);
    else
        caption += "  F0 --";
    caption += "  map " + juce::String (displayMappedMidi, 1)
               + "  tgt " + juce::String (static_cast<int> (displayTargetCount));

    g.setColour (juce::Colour (0xffaab4be));
    g.setFont (11.0f);
    g.drawText (caption, bounds.reduced (10.0f, 4.0f).removeFromTop (14.0f),
                juce::Justification::centredLeft);
}

} // namespace ColorMap
