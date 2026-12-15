#include "auralis/layout/LayoutEngine.hpp"

#include <algorithm>
#include <cmath>

#include "auralis/layout/EdgeInsets.hpp"
#include "auralis/layout/FlexLayout.hpp"

namespace auralis {

namespace {

bool laysOutChildren(const LayoutNode& node)
{
    // A node without a measurement callback is an (possibly empty) container, so
    // an empty flex container still contributes its padding.
    return node.isContainer() || !node.measureContent;
}

Size finiteSize(const Size& size)
{
    const auto sanitize = [](float value) {
        return std::isfinite(value) ? std::max(0.0f, value) : 0.0f;
    };
    return Size{sanitize(size.width), sanitize(size.height)};
}

} // namespace

Size LayoutEngine::measure(LayoutNode& node, const Constraints& constraints)
{
    Size size{};
    if (!laysOutChildren(node)) {
        size = node.measureContent ? node.measureContent(constraints) : Size{};
    }
    else {
        const EdgeInsets& padding = node.container.padding;
        const Constraints inner = padding.deflate(constraints);
        const bool horizontal = node.container.direction == FlexDirection::Row;

        const FlexLayoutResult result =
            FlexLayout::resolve(node.container,
                                node.children,
                                horizontal ? inner.maxWidth : inner.maxHeight,
                                horizontal ? inner.maxHeight : inner.maxWidth,
                                false);
        size = Size{result.contentSize.width + padding.horizontal(),
                    result.contentSize.height + padding.vertical()};
    }

    node.measuredSize = constraints.constrain(finiteSize(size));
    return node.measuredSize;
}

void LayoutEngine::arrange(LayoutNode& node, const Rect& bounds)
{
    node.frame = bounds;
    node.measuredSize = bounds.size();
    if (!node.isContainer()) {
        // Leaves are placed by the owner of the callback (a widget, a test), the
        // engine only assigns their frame.
        return;
    }

    const EdgeInsets& padding = node.container.padding;
    const Rect inner = padding.deflate(bounds);
    const bool horizontal = node.container.direction == FlexDirection::Row;

    const FlexLayoutResult result =
        FlexLayout::resolve(node.container,
                            node.children,
                            horizontal ? inner.width : inner.height,
                            horizontal ? inner.height : inner.width,
                            true);

    for (std::size_t index = 0; index < node.children.size(); ++index) {
        LayoutNode* child = node.children[index];
        if (!child) {
            continue;
        }
        const FlexItemPlacement& placement = result.placements[index];
        const Rect frame{inner.x + placement.x,
                         inner.y + placement.y,
                         placement.width,
                         placement.height};
        if (child->isContainer()) {
            // Nested flex containers lay out recursively against their own frame.
            arrange(*child, frame);
        }
        else {
            child->frame = frame;
            child->measuredSize = frame.size();
        }
    }
}

Size LayoutEngine::layout(LayoutNode& node, const Constraints& constraints)
{
    const Size size = measure(node, constraints);
    arrange(node, Rect{0.0f, 0.0f, size.width, size.height});
    return size;
}

} // namespace auralis
