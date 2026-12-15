#pragma once

#include "auralis/styling/Color.hpp"

namespace auralis {

struct BoxStyle {
    Color background = Color::Transparent;
    Color borderColor = Color::Transparent;
    float borderWidth = 0.0f;
    float borderRadius = 0.0f;

    /**
     * Soft drop shadow strength in pixels; 0 disables it. The renderer spreads the
     * shadow over a few layers, so larger values read as "higher above the page".
     */
    float elevation = 0.0f;
    Color shadowColor{0.0f, 0.0f, 0.0f, 0.24f};

    bool hasBackground() const { return !background.isTransparent(); }
    bool hasBorder() const { return borderWidth > 0.0f && !borderColor.isTransparent(); }
    bool hasShadow() const { return elevation > 0.0f && !shadowColor.isTransparent(); }

    bool operator==(const BoxStyle&) const = default;
};

} // namespace auralis
