#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ColorMap
{
namespace MathUtils
{
    inline constexpr float pi = 3.14159265358979323846f;
    inline constexpr float twoPi = 6.28318530717958647692f;

    inline float dbToGain (float db) noexcept
    {
        return std::pow (10.0f, db * 0.05f);
    }

    inline float gainToDb (float gain) noexcept
    {
        return 20.0f * std::log10 (std::max (gain, 1.0e-12f));
    }

    inline float clamp (float v, float lo, float hi) noexcept
    {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    inline bool isPowerOfTwo (int v) noexcept
    {
        return v > 0 && (v & (v - 1)) == 0;
    }
}
} // namespace ColorMap
