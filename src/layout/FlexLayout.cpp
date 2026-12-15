#include "auralis/layout/FlexLayout.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "auralis/layout/LayoutEngine.hpp"

namespace auralis {

namespace {

/** Maps main/cross axis lengths onto width/height for a given direction. */
struct Axis {
    bool horizontal = true;

    float mainOf(const Size& size) const { return horizontal ? size.width : size.height; }
    float crossOf(const Size& size) const { return horizontal ? size.height : size.width; }
    Size size(float main, float cross) const
    {
        return horizontal ? Size{main, cross} : Size{cross, main};
    }
};

float limitOf(float available, float reserved)
{
    if (!std::isfinite(available)) {
        return kInfinity;
    }
    return std::max(0.0f, available - reserved);
}

/** Absolute, never NaN and never negative: the engine's output contract. */
float safeLength(float value)
{
    if (!std::isfinite(value)) {
        return 0.0f;
    }
    return std::max(0.0f, value);
}

float safeOffset(float value)
{
    return std::isfinite(value) ? value : 0.0f;
}

AlignSelf resolveAlignSelf(AlignSelf self, AlignItems items)
{
    if (self != AlignSelf::Auto) {
        return self;
    }
    switch (items) {
    case AlignItems::Start:
        return AlignSelf::Start;
    case AlignItems::End:
        return AlignSelf::End;
    case AlignItems::Center:
        return AlignSelf::Center;
    case AlignItems::Stretch:
        return AlignSelf::Stretch;
    case AlignItems::Baseline:
        return AlignSelf::Baseline;
    }
    return AlignSelf::Start;
}

/** One flex item during resolution. Sizes exclude the item's own margins. */
struct Item {
    LayoutNode* node = nullptr;

    float marginMainStart = 0.0f;
    float marginMainEnd = 0.0f;
    float marginCrossStart = 0.0f;
    float marginCrossEnd = 0.0f;

    float minMain = 0.0f;
    float maxMain = kInfinity;
    float minCross = 0.0f;
    float maxCross = kInfinity;

    float grow = 0.0f;
    float shrink = 0.0f;

    float baseMain = 0.0f;     // flex base size
    float hypothetical = 0.0f; // base size clamped by min/max
    float target = 0.0f;       // resolved main size
    float cross = 0.0f;        // measured cross size
    float baseline = 0.0f;     // from the item's cross start, margins included
    bool frozen = false;

    float marginMain() const { return marginMainStart + marginMainEnd; }
    float marginCross() const { return marginCrossStart + marginCrossEnd; }
    float outerMain() const { return target + marginMain(); }
    float outerCross() const { return cross + marginCross(); }
    float hypotheticalOuterMain() const { return hypothetical + marginMain(); }
};

struct Line {
    std::vector<Item*> items;
    float crossSize = 0.0f;
    float mainUsed = 0.0f;
    float crossOffset = 0.0f;
    float baseline = 0.0f;
    float cursor = 0.0f;
    float extraGap = 0.0f;
};

enum class FlexFactor {
    Grow,
    Shrink
};

float factorOf(const Item& item, FlexFactor factor)
{
    return factor == FlexFactor::Grow ? item.grow : item.baseMain * item.shrink;
}

/**
 * Freeze-and-redistribute: hand every unfrozen item its proportional share,
 * freeze the ones that hit a min/max bound, then redistribute what is left over
 * among the remaining unfrozen items until the free space is consumed or no item
 * can move any further.
 */
void distribute(Line& line, float freeSpace, FlexFactor factor)
{
    float totalFactor = 0.0f;
    for (const Item* item : line.items) {
        totalFactor += std::max(0.0f, factorOf(*item, factor));
    }
    if (!(totalFactor > 0.0f)) {
        return;
    }

    float remaining = freeSpace;
    // Every round freezes at least one item, so the item count bounds the rounds.
    for (std::size_t round = 0; round <= line.items.size() && remaining != 0.0f; ++round) {
        float roundFactor = 0.0f;
        for (const Item* item : line.items) {
            if (!item->frozen) {
                roundFactor += std::max(0.0f, factorOf(*item, factor));
            }
        }
        if (!(roundFactor > 0.0f)) {
            return;
        }

        const float scale = remaining / roundFactor;
        float moved = 0.0f;
        bool clampedAny = false;
        for (Item* item : line.items) {
            if (item->frozen) {
                continue;
            }
            const float factorValue = std::max(0.0f, factorOf(*item, factor));
            if (!(factorValue > 0.0f)) {
                item->frozen = true;
                continue;
            }
            const float candidate = item->target + scale * factorValue;
            const float resolved = std::min(std::max(candidate, item->minMain), item->maxMain);
            moved += resolved - item->target;
            item->target = resolved;
            if (resolved != candidate) {
                // Bound hit: this item stops participating in this direction.
                item->frozen = true;
                clampedAny = true;
            }
        }

        remaining -= moved;
        if (!clampedAny) {
            return;
        }
    }
}

/** Grow or shrink one line's items to fill `availableMain` (when it is bounded). */
void resolveFlexibleLengths(Line& line, float availableMain, float gap)
{
    float sumHypothetical = 0.0f;
    for (Item* item : line.items) {
        item->target = item->hypothetical;
        item->frozen = false;
        sumHypothetical += item->hypotheticalOuterMain();
    }
    if (!std::isfinite(availableMain)) {
        // Unbounded main axis: every item keeps its hypothetical size.
        return;
    }

    const float gapTotal = line.items.size() > 1
                               ? gap * static_cast<float>(line.items.size() - 1)
                               : 0.0f;
    const float freeSpace = availableMain - sumHypothetical - gapTotal;
    if (freeSpace > 0.0f) {
        distribute(line, freeSpace, FlexFactor::Grow);
    }
    else if (freeSpace < 0.0f) {
        // Negative space is shared by the *scaled* shrink factor, so a larger
        // base size loses more pixels than a small one.
        distribute(line, freeSpace, FlexFactor::Shrink);
    }
}

/** Flex base size, measured cross size and baseline of one item. */
void measureItem(Item& item,
                 const FlexStyle& style,
                 const Axis& axis,
                 float availableMain,
                 float availableCross)
{
    const float mainLimit = limitOf(availableMain, item.marginMain());
    const float crossLimit = limitOf(availableCross, item.marginCross());

    // The flex base size is the item's *content* size, measured with an
    // unbounded main axis so a narrow container does not turn a large item into a
    // small one before grow/shrink gets to see it.
    //
    // The cross axis stays bounded by the space the parent can offer: otherwise a
    // wrapping child (a `Wrap` row inside a bounded column, for instance) would
    // squeeze itself into a single line while measuring, report one line of
    // height, and then overlap its siblings once it is arranged at the real
    // width. The bound never drops under the item's own min cross size.
    const float probeCrossMax =
        std::isfinite(crossLimit) ? std::max(item.minCross, std::min(item.maxCross, crossLimit))
                                  : item.maxCross;
    const Constraints probe = axis.horizontal
                                  ? Constraints{item.minMain, item.maxMain, item.minCross, probeCrossMax}
                                  : Constraints{item.minCross, probeCrossMax, item.minMain, item.maxMain};
    const Size measured = LayoutEngine::measure(*item.node, probe);
    item.baseMain = axis.mainOf(measured);
    item.cross = axis.crossOf(measured);

    if (!style.basis.isAuto()) {
        // Percentage basis needs a bounded main axis; without one it falls back
        // to the measured content size.
        const float resolved = style.basis.resolveOr(mainLimit, item.baseMain);
        item.baseMain = std::isfinite(resolved) ? std::max(0.0f, resolved) : item.baseMain;

        const float tightMain = item.baseMain;
        const Constraints tight = axis.horizontal
                                      ? Constraints{tightMain, tightMain, item.minCross, probeCrossMax}
                                      : Constraints{item.minCross, probeCrossMax, tightMain, tightMain};
        const Size remeasured = LayoutEngine::measure(*item.node, tight);
        item.cross = axis.crossOf(remeasured);
    }

    item.baseMain = safeLength(item.baseMain);
    item.cross = safeLength(std::min(std::max(item.cross, item.minCross), item.maxCross));
    item.hypothetical = std::min(std::max(item.baseMain, item.minMain), item.maxMain);

    // Fallback baseline: the item's cross axis end, i.e. its content height for
    // a row. Margins are included so items with different margins still line up.
    item.baseline = item.marginCrossStart + item.cross;
    if (item.node->baseline) {
        const float value = item.node->baseline();
        if (std::isfinite(value)) {
            item.baseline = item.marginCrossStart + std::max(0.0f, value);
        }
    }
}

AlignSelf alignSelfOf(const Item& item, const FlexContainerStyle& style)
{
    return item.node ? resolveAlignSelf(item.node->flex.alignSelf, style.alignItems)
                     : resolveAlignSelf(AlignSelf::Auto, style.alignItems);
}

void justifyLine(Line& line, const FlexContainerStyle& style, float availableMain, float gap)
{
    const float count = static_cast<float>(line.items.size());
    const float gapTotal = line.items.size() > 1 ? gap * (count - 1.0f) : 0.0f;

    float used = gapTotal;
    for (const Item* item : line.items) {
        used += item->outerMain();
    }
    line.mainUsed = used;

    const float free = std::isfinite(availableMain) ? std::max(0.0f, availableMain - used) : 0.0f;
    line.cursor = 0.0f;
    line.extraGap = 0.0f;
    switch (style.justifyContent) {
    case JustifyContent::Start:
        break;
    case JustifyContent::End:
        line.cursor = free;
        break;
    case JustifyContent::Center:
        line.cursor = free * 0.5f;
        break;
    case JustifyContent::SpaceBetween:
        line.extraGap = line.items.size() > 1 ? free / (count - 1.0f) : 0.0f;
        break;
    case JustifyContent::SpaceAround:
        if (!line.items.empty()) {
            line.extraGap = free / count;
            line.cursor = line.extraGap * 0.5f;
        }
        break;
    case JustifyContent::SpaceEvenly:
        line.extraGap = free / (count + 1.0f);
        line.cursor = line.extraGap;
        break;
    }
}

} // namespace

FlexLayoutResult FlexLayout::resolve(const FlexContainerStyle& style,
                                    const std::vector<LayoutNode*>& items,
                                    float availableMain,
                                    float availableCross,
                                    bool crossIsDefinite)
{
    const Axis axis{style.direction == FlexDirection::Row};
    const bool wrapping = style.wrap != FlexWrap::NoWrap;
    const float gap = safeLength(style.gap);
    const float mainSpace = std::isnan(availableMain) ? kInfinity : availableMain;
    const float crossSpace = std::isnan(availableCross) ? kInfinity : availableCross;

    FlexLayoutResult result;
    result.placements.resize(items.size());
    if (items.empty()) {
        return result;
    }

    std::vector<Item> resolvedItems;
    resolvedItems.reserve(items.size());
    for (LayoutNode* node : items) {
        Item item;
        item.node = node;
        if (!node) {
            resolvedItems.push_back(item);
            continue;
        }

        const FlexStyle& flexStyle = node->flex;
        const EdgeInsets& margin = flexStyle.margin;
        if (axis.horizontal) {
            item.marginMainStart = margin.left;
            item.marginMainEnd = margin.right;
            item.marginCrossStart = margin.top;
            item.marginCrossEnd = margin.bottom;
            item.minMain = safeLength(flexStyle.minWidth);
            item.maxMain = std::max(item.minMain, flexStyle.maxWidth);
            item.minCross = safeLength(flexStyle.minHeight);
            item.maxCross = std::max(item.minCross, flexStyle.maxHeight);
        }
        else {
            item.marginMainStart = margin.top;
            item.marginMainEnd = margin.bottom;
            item.marginCrossStart = margin.left;
            item.marginCrossEnd = margin.right;
            item.minMain = safeLength(flexStyle.minHeight);
            item.maxMain = std::max(item.minMain, flexStyle.maxHeight);
            item.minCross = safeLength(flexStyle.minWidth);
            item.maxCross = std::max(item.minCross, flexStyle.maxWidth);
        }
        item.grow = safeLength(flexStyle.grow);
        item.shrink = safeLength(flexStyle.shrink);

        measureItem(item, flexStyle, axis, mainSpace, crossSpace);
        resolvedItems.push_back(item);
    }

    // Line breaking: greedy fill of the main axis, margins and gap included.
    std::vector<Line> lines(1);
    float lineSum = 0.0f;
    for (Item& item : resolvedItems) {
        const float outer = item.hypotheticalOuterMain();
        if (lines.back().items.empty()) {
            lineSum = outer;
        }
        else {
            const float needed = lineSum + gap + outer;
            if (wrapping && std::isfinite(mainSpace) && needed > mainSpace) {
                lines.emplace_back();
                lineSum = outer;
            }
            else {
                lineSum = needed;
            }
        }
        lines.back().items.push_back(&item);
    }

    // Per line: flexible lengths, cross size, main axis justification, baseline.
    for (Line& line : lines) {
        resolveFlexibleLengths(line, mainSpace, gap);

        float maxOuterCross = 0.0f;
        for (const Item* item : line.items) {
            maxOuterCross = std::max(maxOuterCross, safeLength(item->outerCross()));
        }
        // A single line inside a definite cross axis spans the whole content box,
        // which is what makes `Stretch` fill the container.
        line.crossSize = (!wrapping && crossIsDefinite && std::isfinite(crossSpace))
                             ? std::max(0.0f, crossSpace)
                             : maxOuterCross;

        justifyLine(line, style, mainSpace, gap);

        float baseline = 0.0f;
        bool hasBaseline = false;
        for (const Item* item : line.items) {
            if (alignSelfOf(*item, style) == AlignSelf::Baseline) {
                baseline = hasBaseline ? std::max(baseline, item->baseline) : item->baseline;
                hasBaseline = true;
            }
        }
        line.baseline = hasBaseline ? baseline : 0.0f;
    }

    // Cross axis stacking of the lines, reversed for `WrapReverse`.
    float totalCross = 0.0f;
    for (const Line& line : lines) {
        totalCross += line.crossSize;
    }
    if (lines.size() > 1) {
        totalCross += gap * static_cast<float>(lines.size() - 1);
    }

    float crossCursor = 0.0f;
    for (Line& line : lines) {
        if (style.wrap == FlexWrap::WrapReverse) {
            line.crossOffset = totalCross - crossCursor - line.crossSize;
        }
        else {
            line.crossOffset = crossCursor;
        }
        crossCursor += line.crossSize + gap;
    }

    float mainContent = 0.0f;
    for (const Line& line : lines) {
        mainContent = std::max(mainContent, line.mainUsed);
    }
    result.contentSize = axis.size(safeLength(mainContent), safeLength(totalCross));

    // Placements, relative to the container's content box.
    std::size_t placementIndex = 0;
    for (Line& line : lines) {
        float cursor = line.cursor;
        for (Item* item : line.items) {
            float crossSize = item->cross;
            float crossOffset = line.crossOffset + item->marginCrossStart;

            switch (alignSelfOf(*item, style)) {
            case AlignSelf::Start:
                break;
            case AlignSelf::End:
                crossOffset = line.crossOffset + std::max(0.0f, line.crossSize - item->outerCross()) +
                              item->marginCrossStart;
                break;
            case AlignSelf::Center:
                crossOffset = line.crossOffset +
                              std::max(0.0f, (line.crossSize - item->outerCross()) * 0.5f) +
                              item->marginCrossStart;
                break;
            case AlignSelf::Stretch:
                crossSize = std::min(std::max(line.crossSize - item->marginCross(), item->minCross),
                                     item->maxCross);
                crossOffset = line.crossOffset + item->marginCrossStart;
                break;
            case AlignSelf::Baseline:
                crossOffset = line.crossOffset + std::max(0.0f, line.baseline - item->baseline);
                break;
            case AlignSelf::Auto:
                break;
            }

            const float mainOffset = cursor + item->marginMainStart;
            const bool horizontal = axis.horizontal;
            FlexItemPlacement& placement = result.placements[placementIndex++];
            placement.x = safeOffset(horizontal ? mainOffset : crossOffset);
            placement.y = safeOffset(horizontal ? crossOffset : mainOffset);
            placement.width = safeLength(horizontal ? item->target : crossSize);
            placement.height = safeLength(horizontal ? crossSize : item->target);

            cursor += item->outerMain() + gap + line.extraGap;
        }
    }

    return result;
}

} // namespace auralis
