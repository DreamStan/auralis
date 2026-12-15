#pragma once

#include <vector>

#include "auralis/layout/FlexStyle.hpp"
#include "auralis/layout/LayoutNode.hpp"
#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

/** Placement of one flex item, relative to its container's content box. */
struct FlexItemPlacement {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    bool operator==(const FlexItemPlacement&) const = default;
};

/** Outcome of one container's flex resolution. */
struct FlexLayoutResult {
    /** Size of the children area, already mapped to width/height. */
    Size contentSize{};
    /** One entry per input item, same order. */
    std::vector<FlexItemPlacement> placements{};
};

/**
 * The CSS flexbox algorithm for a single container.
 *
 * Covers line breaking, flexible length resolution (grow/shrink weighted by
 * `baseSize * shrinkFactor` with min/max freeze-and-redistribute), main axis
 * justification, cross axis alignment including baseline, wrap reverse and
 * gap/margin/padding. Nested containers are handled by whichever caller
 * implements `LayoutNode::measureContent`; `LayoutEngine` recurses.
 *
 * Pure math: no widgets, no rendering, no global state.
 */
class FlexLayout {
public:
    /**
     * @param availableMain  content box extent on the main axis, `kInfinity` when unbounded
     * @param availableCross content box extent on the cross axis, `kInfinity` when unbounded
     * @param crossIsDefinite true during Arrange: a single line fills the whole cross
     *        extent, so `Stretch` items get the full cross size.
     */
    static FlexLayoutResult resolve(const FlexContainerStyle& style,
                                    const std::vector<LayoutNode*>& items,
                                    float availableMain,
                                    float availableCross,
                                    bool crossIsDefinite);
};

} // namespace auralis
