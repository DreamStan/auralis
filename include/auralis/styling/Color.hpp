#pragma once

#include <string>
#include <string_view>

namespace auralis {

/** RGBA color with float channels in the range [0, 1]. */
class Color {
public:
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;

    constexpr Color() = default;
    constexpr Color(float red, float green, float blue, float alpha = 1.0f)
        : r(red), g(green), b(blue), a(alpha)
    {
    }

    /** Parses "#RRGGBB", "#RRGGBBAA"; the leading '#' is optional. */
    Color(std::string_view hex);

    static Color fromHex(std::string_view hex);

    // Defined out of line: a static data member cannot be initialized while the
    // class is still incomplete.
    static const Color White;
    static const Color Black;
    static const Color Transparent;
    static const Color Red;
    static const Color Green;
    static const Color Blue;

    /** Linear interpolation from `from` to `to`; `t` is clamped to [0, 1]. */
    static Color lerp(const Color& from, const Color& to, float t);

    Color withAlpha(float alpha) const { return Color{r, g, b, alpha}; }
    /** Mixes towards white by `amount` in [0, 1]. */
    Color lighter(float amount) const;
    /** Mixes towards black by `amount` in [0, 1]. */
    Color darker(float amount) const;

    bool isTransparent() const { return a <= 0.0f; }

    bool operator==(const Color&) const = default;
};

} // namespace auralis
