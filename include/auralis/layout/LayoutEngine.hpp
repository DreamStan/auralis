#pragma once

#include "auralis/layout/Constraints.hpp"
#include "auralis/layout/LayoutNode.hpp"
#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

/**
 * Two phase layout driver: Measure, then Arrange.
 *
 * `measure` resolves every size top down (a container asks `FlexLayout` for its
 * line sizes) and stores the result in `LayoutNode::measuredSize`. `arrange`
 * assigns `LayoutNode::frame` and recurses into nested containers, so a layout
 * tree built out of `LayoutNode`s lays itself out completely.
 */
class LayoutEngine {
public:
    /** Measure pass: pure sizing, no frames are assigned. */
    static Size measure(LayoutNode& node, const Constraints& constraints);

    /** Arrange pass: assigns this node's frame and the frames of its descendants. */
    static void arrange(LayoutNode& node, const Rect& bounds);

    /** Measure then arrange at the origin, sized from `constraints`. */
    static Size layout(LayoutNode& node, const Constraints& constraints);
};

} // namespace auralis
