#pragma once

#include <algorithm>
#include <cmath>
#include <limits>

namespace auralis {

/** Value used for "no limit" on a layout axis. */
inline constexpr float kInfinity = std::numeric_limits<float>::infinity();

struct Point {
    float x = 0.0f;
    float y = 0.0f;

    Point() = default;
    Point(float xValue, float yValue) : x(xValue), y(yValue) {}

    Point translated(float dx, float dy) const { return Point{x + dx, y + dy}; }

    friend bool operator==(const Point&, const Point&) = default;
};

struct Size {
    float width = 0.0f;
    float height = 0.0f;

    Size() = default;
    Size(float widthValue, float heightValue) : width(widthValue), height(heightValue) {}

    static Size zero();

    bool isEmpty() const { return width <= 0.0f || height <= 0.0f; }

    friend bool operator==(const Size&, const Size&) = default;
};

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    Rect() = default;
    Rect(float xValue, float yValue, float widthValue, float heightValue);
    Rect(const Point& origin, const Size& size);

    Point origin() const { return Point{x, y}; }
    Size size() const { return Size{width, height}; }
    float right() const { return x + width; }
    float bottom() const { return y + height; }
    Point center() const;

    bool contains(float px, float py) const;
    bool contains(const Point& point) const { return contains(point.x, point.y); }
    bool isEmpty() const { return width <= 0.0f || height <= 0.0f; }

    /** Shrinks the rectangle by the given edge distances. */
    Rect inset(float top, float rightValue, float bottomValue, float leftValue) const;
    Rect translated(float dx, float dy) const;

    bool operator==(const Rect&) const = default;
};

/** A dimension that is either automatic, an absolute pixel value or a percentage. */
class Dimension {
public:
    enum class Kind {
        Auto,
        Px,
        Percent
    };

    constexpr Dimension() = default;

    /** Implicit so that `SizedBox(100.0f, 40.0f)` reads naturally. */
    constexpr Dimension(float pixels) : kind_(Kind::Px), value_(pixels) {}

    static constexpr Dimension px(float pixels) { return Dimension{pixels}; }

    static constexpr Dimension percent(float percentValue)
    {
        Dimension dimension;
        dimension.kind_ = Kind::Percent;
        dimension.value_ = percentValue;
        return dimension;
    }

    static constexpr Dimension autoValue() { return Dimension{}; }

    constexpr Kind kind() const { return kind_; }
    constexpr float value() const { return value_; }
    constexpr bool isAuto() const { return kind_ == Kind::Auto; }

    /**
     * Resolves the dimension against an available length.
     * Auto and percentages without a bounded available length fall back to `fallback`.
     */
    float resolveOr(float available, float fallback) const;

private:
    Kind kind_ = Kind::Auto;
    float value_ = 0.0f;
};

} // namespace auralis
