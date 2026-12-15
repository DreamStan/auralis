#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

Size Size::zero()
{
    return Size{0.0f, 0.0f};
}

Rect::Rect(float xValue, float yValue, float widthValue, float heightValue)
    : x(xValue), y(yValue), width(widthValue), height(heightValue)
{
}

Rect::Rect(const Point& origin, const Size& size)
    : x(origin.x), y(origin.y), width(size.width), height(size.height)
{
}

Point Rect::center() const
{
    return Point{x + width * 0.5f, y + height * 0.5f};
}

bool Rect::contains(float px, float py) const
{
    return px >= x && px <= right() && py >= y && py <= bottom();
}

Rect Rect::inset(float top, float rightValue, float bottomValue, float leftValue) const
{
    return Rect{x + leftValue,
                y + top,
                std::max(0.0f, width - leftValue - rightValue),
                std::max(0.0f, height - top - bottomValue)};
}

Rect Rect::translated(float dx, float dy) const
{
    return Rect{x + dx, y + dy, width, height};
}

float Dimension::resolveOr(float available, float fallback) const
{
    switch (kind_) {
    case Kind::Px:
        return value_;
    case Kind::Percent:
        return std::isfinite(available) ? available * value_ * 0.01f : fallback;
    case Kind::Auto:
        break;
    }
    return fallback;
}

} // namespace auralis
