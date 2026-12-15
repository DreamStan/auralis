#pragma once

#include <algorithm>
#include <cmath>

#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

/** Box constraints handed to `Widget::measure`. */
struct Constraints {
    float minWidth = 0.0f;
    float maxWidth = kInfinity;
    float minHeight = 0.0f;
    float maxHeight = kInfinity;

    Constraints() = default;
    Constraints(float minW, float maxW, float minH, float maxH);

    /** Child must be exactly `size`. */
    static Constraints tight(Size size);
    /** Child may be anything up to `size`. */
    static Constraints loose(Size size);
    /** No limits at all. */
    static Constraints unbounded();

    Size constrain(Size size) const;
    float constrainWidth(float width) const;
    float constrainHeight(float height) const;

    bool isBoundedWidth() const { return std::isfinite(maxWidth); }
    bool isBoundedHeight() const { return std::isfinite(maxHeight); }
    bool isTightWidth() const { return minWidth >= maxWidth; }
    bool isTightHeight() const { return minHeight >= maxHeight; }

    bool operator==(const Constraints&) const = default;
};

} // namespace auralis
