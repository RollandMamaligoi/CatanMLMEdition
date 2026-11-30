#pragma once

#include <algorithm>
#include <cstdint>

namespace catan::ui
{

struct Color
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;

    constexpr Color WithAlpha(std::uint8_t alpha) const
    {
        return {r, g, b, alpha};
    }

    constexpr Color Scaled(float factor) const
    {
        const auto scale = [factor](std::uint8_t channel) {
            return static_cast<std::uint8_t>(std::clamp(static_cast<float>(channel) * factor, 0.0f, 255.0f));
        };
        return {scale(r), scale(g), scale(b), a};
    }

    constexpr float Luminance() const
    {
        return (0.299f * static_cast<float>(r) + 0.587f * static_cast<float>(g) + 0.114f * static_cast<float>(b)) /
               255.0f;
    }
};

} // namespace catan::ui
