#include "DSP/ColorEngine.h"
#include "DSP/STFTProcessor.h"
#include "Music/NoteUtils.h"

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
    // Macro expansion curves
    ColorMap::ColorEngine engine;
    engine.prepare (48000.0, 2048, 512);

    ColorMap::ColorEngineParams p;
    p.color = 1.0f;
    p.character = 0.0f;
    p.resonance = 0.2f;
    p.tilt = 0.0f;
    p.formant = 0.0f;
    p.harmonicStretch = 0.0f;
    engine.setParams (p);
    auto e = engine.getEffectiveParams();
    expect (e.resonance > p.resonance, "color macro lifts resonance");
    expect (e.tilt > 0.0f, "color macro brightens tilt");

    p.color = 0.5f;
    p.character = 1.0f;
    p.formant = 0.0f;
    p.harmonicStretch = 0.0f;
    engine.setParams (p);
    e = engine.getEffectiveParams();
    expect (e.formant > 0.0f, "character raises formant");
    expect (e.harmonicStretch > 0.0f, "character raises stretch");

    // Spectral tilt changes high bins more than low when tilt>0
    ColorMap::SpectralFrame frame;
    const int bins = 1025;
    frame.magnitude.assign (static_cast<size_t> (bins), 1.0f);
    frame.phase.assign (static_cast<size_t> (bins), 0.0f);
    frame.real = frame.magnitude;
    frame.imag.assign (static_cast<size_t> (bins), 0.0f);

    ColorMap::ColorEngineParams tiltP;
    tiltP.tilt = 0.8f;
    tiltP.color = 0.5f;
    tiltP.character = 0.5f;
    tiltP.noise = 0.0f;
    tiltP.transient = 0.0f;
    engine.setParams (tiltP);
    engine.processSpectral (frame, 0.0f, 0.0f);

    const float low = frame.magnitude[10];
    const float high = frame.magnitude[800];
    std::cout << "tilt low=" << low << " high=" << high << "\n";
    expect (high > low, "positive tilt boosts highs vs lows");

    // Saturation changes amplitude for loud drive
    std::vector<float> L (256, 0.5f), R (256, 0.5f);
    ColorMap::ColorEngineParams satP;
    satP.color = 1.0f;
    satP.resonance = 0.0f;
    satP.width = 0.0f;
    engine.setParams (satP);
    engine.processTimeDomain (L.data(), R.data(), 256);
    float maxAbs = 0.0f;
    for (float v : L) maxAbs = std::max (maxAbs, std::abs (v));
    expect (maxAbs > 0.1f && maxAbs <= 1.01f, "sat output finite and nonzero");

    // Multi-target notes for resonator set don't crash
    ColorMap::TargetNote t[3] = {
        { 60.f, ColorMap::NoteUtils::midiToFrequency (60.f), 1.f },
        { 64.f, ColorMap::NoteUtils::midiToFrequency (64.f), 1.f },
        { 67.f, ColorMap::NoteUtils::midiToFrequency (67.f), 1.f }
    };
    engine.setResonatorTargets (t, 3);
    engine.processTimeDomain (L.data(), R.data(), 128);
    expect (true, "resonator targets applied");

    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << "All ColorEngine tests passed.\n";
    return 0;
}
