#include "auralis/layout/EdgeInsets.hpp"

namespace auralis {

EdgeInsets::EdgeInsets(float topValue, float rightValue, float bottomValue, float leftValue)
    : top(topValue), right(rightValue), bottom(bottomValue), left(leftValue)
{
}

EdgeInsets EdgeInsets::all(float value)
{
    return EdgeInsets{value, value, value, value};
}

EdgeInsets EdgeInsets::symmetric(float vertical, float horizontal)
{
    return EdgeInsets{vertical, horizontal, vertical, horizontal};
}

EdgeInsets EdgeInsets::only(float topValue, float rightValue, float bottomValue, float leftValue)
{
    return EdgeInsets{topValue, rightValue, bottomValue, leftValue};
}

bool EdgeInsets::isZero() const
{
    return top == 0.0f && right == 0.0f && bottom == 0.0f && left == 0.0f;
}

Rect EdgeInsets::deflate(const Rect& rect) const
{
    return rect.inset(top, right, bottom, left);
}

Rect EdgeInsets::inflate(const Rect& rect) const
{
    return Rect{rect.x - left, rect.y - top, rect.width + horizontal(), rect.height + vertical()};
}

Constraints EdgeInsets::deflate(const Constraints& constraints) const
{
    return Constraints{constraints.minWidth - horizontal(),
                       constraints.maxWidth - horizontal(),
                       constraints.minHeight - vertical(),
                       constraints.maxHeight - vertical()};
}

} // namespace auralis
