#pragma once

#include "auralis/layout/Constraints.hpp"
#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

/** Four edge distances, used for padding, margin and border insets. */
struct EdgeInsets {
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
    float left = 0.0f;

    EdgeInsets() = default;
    EdgeInsets(float topValue, float rightValue, float bottomValue, float leftValue);

    static EdgeInsets all(float value);
    static EdgeInsets symmetric(float vertical, float horizontal);
    static EdgeInsets only(float topValue = 0.0f,
                           float rightValue = 0.0f,
                           float bottomValue = 0.0f,
                           float leftValue = 0.0f);

    float horizontal() const { return left + right; }
    float vertical() const { return top + bottom; }
    bool isZero() const;

    /** Removes the edges from a rectangle (padding box -> content box). */
    Rect deflate(const Rect& rect) const;
    /** Adds the edges to a rectangle (content box -> padding box). */
    Rect inflate(const Rect& rect) const;
    /** Removes the edges from a constraint set (never below zero). */
    Constraints deflate(const Constraints& constraints) const;

    bool operator==(const EdgeInsets&) const = default;
};

} // namespace auralis
