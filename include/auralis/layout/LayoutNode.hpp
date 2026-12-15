#pragma once

#include <functional>
#include <vector>

#include "auralis/layout/Constraints.hpp"
#include "auralis/layout/FlexStyle.hpp"
#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

/** Measures a leaf node's content for the given constraints. */
using LeafMeasure = std::function<Size(const Constraints&)>;

/**
 * Optional first baseline of a leaf, as a distance from the node's cross axis
 * start (the top edge for a row). When empty, the node's cross axis end is used.
 */
using LeafBaseline = std::function<float()>;

/**
 * A node of the layout tree.
 *
 * Pure data plus two callbacks: the flex engine never knows what a leaf actually
 * is, so the same algorithm drives headless unit tests and widgets.
 *
 * A node with children is a flex container and is laid out by `FlexLayout`; a
 * node without children is a leaf that is sized through `measureContent`.
 * Children are non-owning: the caller owns the storage (widgets own their
 * children, tests own a pool).
 */
struct LayoutNode {
    /** Properties of this node as a flex item inside its parent. */
    FlexStyle flex{};
    /** Properties of this node as a flex container for `children`. */
    FlexContainerStyle container{};

    std::vector<LayoutNode*> children{};

    LeafMeasure measureContent{};
    LeafBaseline baseline{};

    /** Result of the last Measure pass. */
    Size measuredSize{};
    /** Result of the last Arrange pass, in the coordinates of the arranged root. */
    Rect frame{};

    bool isContainer() const { return !children.empty(); }

    void addChild(LayoutNode& child) { children.push_back(&child); }
};

} // namespace auralis
