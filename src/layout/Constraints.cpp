#include "auralis/layout/Constraints.hpp"

namespace auralis {

Constraints::Constraints(float minW, float maxW, float minH, float maxH)
    : minWidth(std::max(0.0f, minW)),
      maxWidth(std::max(minWidth, maxW)),
      minHeight(std::max(0.0f, minH)),
      maxHeight(std::max(minHeight, maxH))
{
}

Constraints Constraints::tight(Size size)
{
    return Constraints{size.width, size.width, size.height, size.height};
}

Constraints Constraints::loose(Size size)
{
    return Constraints{0.0f, size.width, 0.0f, size.height};
}

Constraints Constraints::unbounded()
{
    return Constraints{0.0f, kInfinity, 0.0f, kInfinity};
}

Size Constraints::constrain(Size size) const
{
    return Size{constrainWidth(size.width), constrainHeight(size.height)};
}

float Constraints::constrainWidth(float width) const
{
    return std::min(std::max(width, minWidth), maxWidth);
}

float Constraints::constrainHeight(float height) const
{
    return std::min(std::max(height, minHeight), maxHeight);
}

} // namespace auralis
