// Pure math flexbox tests: no widgets, no BUI/ImGui, only LayoutNode geometry.
#include <cmath>
#include <deque>
#include <vector>

#include <gtest/gtest.h>

#include "auralis/layout/FlexLayout.hpp"
#include "auralis/layout/LayoutEngine.hpp"
#include "auralis/layout/LayoutNode.hpp"

using namespace auralis;

namespace {

/** Owns every node so references stay valid while the tree is built. */
struct Pool {
    std::deque<LayoutNode> nodes;

    LayoutNode& leaf(float width, float height, FlexStyle style = {}, LeafBaseline baseline = {})
    {
        nodes.emplace_back();
        LayoutNode& node = nodes.back();
        node.flex = style;
        node.baseline = std::move(baseline);
        node.measureContent = [width, height](const Constraints& constraints) {
            return constraints.constrain(Size{width, height});
        };
        return node;
    }

    LayoutNode& container(FlexContainerStyle style, std::vector<LayoutNode*> children = {})
    {
        nodes.emplace_back();
        LayoutNode& node = nodes.back();
        node.container = style;
        node.children = std::move(children);
        return node;
    }
};

FlexStyle shrinkable(float grow = 0.0f)
{
    FlexStyle style;
    style.grow = grow;
    style.shrink = 1.0f;
    return style;
}

/** Fixed size item that refuses to shrink: overflow stays visible. */
FlexStyle rigid()
{
    FlexStyle style;
    style.shrink = 0.0f;
    return style;
}

FlexContainerStyle rowStyle(JustifyContent justify = JustifyContent::Start, float gap = 0.0f)
{
    FlexContainerStyle style;
    style.direction = FlexDirection::Row;
    style.alignItems = AlignItems::Start;
    style.justifyContent = justify;
    style.gap = gap;
    return style;
}

FlexContainerStyle columnStyle(JustifyContent justify = JustifyContent::Start, float gap = 0.0f)
{
    FlexContainerStyle style;
    style.direction = FlexDirection::Column;
    style.alignItems = AlignItems::Start;
    style.justifyContent = justify;
    style.gap = gap;
    return style;
}

/**
 * Lays out like `WidgetTree::layout` does: measure against the viewport, then
 * arrange the root into the viewport box. Justification and cross axis
 * alignment therefore have the real container size to work with.
 */
Size layoutIn(LayoutNode& node, Size available)
{
    const Size size = LayoutEngine::measure(node, Constraints::loose(available));
    LayoutEngine::arrange(node, Rect{0.0f, 0.0f, available.width, available.height});
    return size;
}

constexpr float kTolerance = 1.0e-4f;

void expectRect(const Rect& rect, float x, float y, float width, float height)
{
    EXPECT_NEAR(rect.x, x, kTolerance);
    EXPECT_NEAR(rect.y, y, kTolerance);
    EXPECT_NEAR(rect.width, width, kTolerance);
    EXPECT_NEAR(rect.height, height, kTolerance);
}

} // namespace

// --- Flex direction -------------------------------------------------------

TEST(FlexEngine, RowPlacesItemsLeftToRight)
{
    Pool pool;
    LayoutNode& first = pool.leaf(40.0f, 20.0f);
    LayoutNode& second = pool.leaf(60.0f, 30.0f);
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    const Size size = layoutIn(root, {300.0f, 100.0f});

    EXPECT_NEAR(size.width, 100.0f, kTolerance);
    EXPECT_NEAR(size.height, 30.0f, kTolerance);
    expectRect(first.frame, 0.0f, 0.0f, 40.0f, 20.0f);
    expectRect(second.frame, 40.0f, 0.0f, 60.0f, 30.0f);
}

TEST(FlexEngine, ColumnPlacesItemsTopToBottom)
{
    Pool pool;
    LayoutNode& first = pool.leaf(10.0f, 20.0f);
    LayoutNode& second = pool.leaf(10.0f, 30.0f);
    LayoutNode& root = pool.container(columnStyle(), {&first, &second});

    const Size size = layoutIn(root, {100.0f, 200.0f});

    EXPECT_NEAR(size.width, 10.0f, kTolerance);
    EXPECT_NEAR(size.height, 50.0f, kTolerance);
    expectRect(first.frame, 0.0f, 0.0f, 10.0f, 20.0f);
    expectRect(second.frame, 0.0f, 20.0f, 10.0f, 30.0f);
}

TEST(FlexEngine, ColumnAppliesGapAndJustify)
{
    Pool pool;
    LayoutNode& first = pool.leaf(10.0f, 20.0f);
    LayoutNode& second = pool.leaf(10.0f, 20.0f);
    LayoutNode& root =
        pool.container(columnStyle(JustifyContent::Center, 10.0f), {&first, &second});

    layoutIn(root, {100.0f, 200.0f});

    // inner 200, content 50 -> free 150 -> start 75
    expectRect(first.frame, 0.0f, 75.0f, 10.0f, 20.0f);
    expectRect(second.frame, 0.0f, 105.0f, 10.0f, 20.0f);
}

// --- Grow -----------------------------------------------------------------

TEST(FlexEngine, GrowSplitsFreeSpaceProportionally)
{
    Pool pool;
    LayoutNode& first = pool.leaf(0.0f, 10.0f, shrinkable(1.0f));
    LayoutNode& second = pool.leaf(0.0f, 10.0f, shrinkable(3.0f));
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    const Size size = layoutIn(root, {200.0f, 50.0f});

    EXPECT_NEAR(size.width, 200.0f, kTolerance);
    EXPECT_NEAR(first.frame.width, 50.0f, kTolerance);
    EXPECT_NEAR(second.frame.width, 150.0f, kTolerance);
    expectRect(second.frame, 50.0f, 0.0f, 150.0f, 10.0f);
}

TEST(FlexEngine, GrowFreezesAtMaxWidthAndRedistributes)
{
    Pool pool;
    FlexStyle capped = shrinkable(1.0f);
    capped.maxWidth = 60.0f;
    LayoutNode& first = pool.leaf(0.0f, 10.0f, capped);
    LayoutNode& second = pool.leaf(0.0f, 10.0f, shrinkable(1.0f));
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    layoutIn(root, {200.0f, 50.0f});

    // naive split would be 100/100; the capped item freezes at 60 and the rest
    // of the free space goes to the only item that can still grow.
    EXPECT_NEAR(first.frame.width, 60.0f, kTolerance);
    EXPECT_NEAR(second.frame.width, 140.0f, kTolerance);
    EXPECT_NEAR(second.frame.x, 60.0f, kTolerance);
}

TEST(FlexEngine, GrowFreezesInSeveralRounds)
{
    Pool pool;
    FlexStyle cappedStyle = shrinkable(1.0f);
    cappedStyle.maxWidth = 40.0f;
    LayoutNode& a = pool.leaf(0.0f, 10.0f, cappedStyle);
    LayoutNode& b = pool.leaf(0.0f, 10.0f, cappedStyle);
    LayoutNode& c = pool.leaf(0.0f, 10.0f, shrinkable(1.0f));
    LayoutNode& root = pool.container(rowStyle(), {&a, &b, &c});

    layoutIn(root, {200.0f, 50.0f});

    // round 1: 66.6 each, both capped items freeze at 40. round 2 gives the
    // remaining 53.3 to the only unfrozen item.
    EXPECT_NEAR(a.frame.width, 40.0f, kTolerance);
    EXPECT_NEAR(b.frame.width, 40.0f, kTolerance);
    EXPECT_NEAR(c.frame.width, 120.0f, kTolerance);
}

TEST(FlexEngine, GrowDoesNothingOnAnUnboundedMainAxis)
{
    Pool pool;
    LayoutNode& first = pool.leaf(30.0f, 10.0f, shrinkable(1.0f));
    LayoutNode& second = pool.leaf(20.0f, 10.0f, shrinkable(1.0f));
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    const Size size = LayoutEngine::layout(root, Constraints::unbounded());

    EXPECT_NEAR(size.width, 50.0f, kTolerance);
    EXPECT_NEAR(first.frame.width, 30.0f, kTolerance);
    EXPECT_NEAR(second.frame.width, 20.0f, kTolerance);
}

// --- Shrink ---------------------------------------------------------------

TEST(FlexEngine, ShrinkIsWeightedByBaseSize)
{
    Pool pool;
    LayoutNode& first = pool.leaf(100.0f, 10.0f, shrinkable());
    LayoutNode& second = pool.leaf(300.0f, 10.0f, shrinkable());
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    layoutIn(root, {200.0f, 50.0f});

    // Overflow 200 is shared by base * shrink (100 : 300), not evenly.
    EXPECT_NEAR(first.frame.width, 50.0f, kTolerance);
    EXPECT_NEAR(second.frame.width, 150.0f, kTolerance);
    EXPECT_NEAR(second.frame.x, 50.0f, kTolerance);
}

TEST(FlexEngine, ShrinkIsWeightedByShrinkFactor)
{
    Pool pool;
    FlexStyle strong = shrinkable();
    strong.shrink = 3.0f;
    LayoutNode& first = pool.leaf(100.0f, 10.0f, shrinkable());
    LayoutNode& second = pool.leaf(100.0f, 10.0f, strong);
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    layoutIn(root, {150.0f, 50.0f});

    // 50px of overflow, shared by base * shrink (100 : 300) -> 12.5 / 37.5.
    EXPECT_NEAR(first.frame.width, 87.5f, kTolerance);
    EXPECT_NEAR(second.frame.width, 62.5f, kTolerance);
    EXPECT_NEAR(second.frame.x, 87.5f, kTolerance);
}

TEST(FlexEngine, ShrinkFreezesAtMinWidthAndRedistributes)
{
    Pool pool;
    FlexStyle floorStyle = shrinkable();
    floorStyle.minWidth = 90.0f;
    LayoutNode& first = pool.leaf(100.0f, 10.0f, floorStyle);
    LayoutNode& second = pool.leaf(100.0f, 10.0f, shrinkable());
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    layoutIn(root, {120.0f, 50.0f});

    // Round 1: both propose 60, the first one is frozen at 90. Round 2 takes the
    // remaining 30 from the second item only.
    EXPECT_NEAR(first.frame.width, 90.0f, kTolerance);
    EXPECT_NEAR(second.frame.width, 30.0f, kTolerance);
}

TEST(FlexEngine, ShrinkZeroOverflowsInsteadOfShrinking)
{
    Pool pool;
    LayoutNode& first = pool.leaf(100.0f, 10.0f, rigid());
    LayoutNode& second = pool.leaf(100.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    layoutIn(root, {150.0f, 50.0f});

    EXPECT_NEAR(first.frame.width, 100.0f, kTolerance);
    EXPECT_NEAR(second.frame.width, 100.0f, kTolerance);
    EXPECT_NEAR(second.frame.x, 100.0f, kTolerance);
}

TEST(FlexEngine, DefaultShrinkKeepsItemsInsideTheContainer)
{
    Pool pool;
    LayoutNode& first = pool.leaf(80.0f, 10.0f);
    LayoutNode& second = pool.leaf(80.0f, 10.0f);
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    const Size size = layoutIn(root, {100.0f, 50.0f});

    EXPECT_NEAR(size.width, 100.0f, kTolerance);
    EXPECT_NEAR(first.frame.width, 50.0f, kTolerance);
    EXPECT_NEAR(second.frame.width, 50.0f, kTolerance);
}

// --- Basis ----------------------------------------------------------------

TEST(FlexEngine, BasisPixelsOverrideContentSize)
{
    Pool pool;
    LayoutNode& item = pool.leaf(50.0f, 10.0f, [] {
        FlexStyle style;
        style.basis = Dimension::px(120.0f);
        return style;
    }());
    LayoutNode& root = pool.container(rowStyle(), {&item});

    const Size size = layoutIn(root, {300.0f, 50.0f});

    EXPECT_NEAR(size.width, 120.0f, kTolerance);
    EXPECT_NEAR(item.frame.width, 120.0f, kTolerance);
}

TEST(FlexEngine, BasisPercentUsesTheBoundedContainerSize)
{
    Pool pool;
    LayoutNode& item = pool.leaf(50.0f, 10.0f, [] {
        FlexStyle style;
        style.basis = Dimension::percent(25.0f);
        return style;
    }());
    LayoutNode& root = pool.container(rowStyle(), {&item});

    const Size size = layoutIn(root, {400.0f, 50.0f});

    EXPECT_NEAR(size.width, 100.0f, kTolerance);
    EXPECT_NEAR(item.frame.width, 100.0f, kTolerance);
}

TEST(FlexEngine, BasisPercentFallsBackToContentWhenUnbounded)
{
    Pool pool;
    LayoutNode& item = pool.leaf(70.0f, 10.0f, [] {
        FlexStyle style;
        style.basis = Dimension::percent(50.0f);
        return style;
    }());
    LayoutNode& root = pool.container(rowStyle(), {&item});

    // No definite container width: the percentage cannot be resolved, so the
    // measured content size wins.
    const Size size = LayoutEngine::measure(root, Constraints::unbounded());

    EXPECT_NEAR(size.width, 70.0f, kTolerance);
    EXPECT_NEAR(item.measuredSize.width, 70.0f, kTolerance);
}

TEST(FlexEngine, BasisAutoUsesTheContentSize)
{
    Pool pool;
    LayoutNode& item = pool.leaf(90.0f, 10.0f);
    LayoutNode& root = pool.container(rowStyle(), {&item});

    layoutIn(root, {300.0f, 50.0f});

    EXPECT_NEAR(item.frame.width, 90.0f, kTolerance);
}

// --- Justify --------------------------------------------------------------

TEST(FlexEngine, JustifyStart)
{
    Pool pool;
    LayoutNode& a = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(JustifyContent::Start), {&a, &b, &c});

    layoutIn(root, {100.0f, 50.0f});

    EXPECT_NEAR(a.frame.x, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 20.0f, kTolerance);
    EXPECT_NEAR(c.frame.x, 40.0f, kTolerance);
}

TEST(FlexEngine, JustifyEnd)
{
    Pool pool;
    LayoutNode& a = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(JustifyContent::End), {&a, &b, &c});

    layoutIn(root, {100.0f, 50.0f});

    EXPECT_NEAR(a.frame.x, 40.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 60.0f, kTolerance);
    EXPECT_NEAR(c.frame.x, 80.0f, kTolerance);
}

TEST(FlexEngine, JustifyCenter)
{
    Pool pool;
    LayoutNode& a = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(JustifyContent::Center), {&a, &b, &c});

    layoutIn(root, {100.0f, 50.0f});

    EXPECT_NEAR(a.frame.x, 20.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 40.0f, kTolerance);
    EXPECT_NEAR(c.frame.x, 60.0f, kTolerance);
}

TEST(FlexEngine, JustifySpaceBetween)
{
    Pool pool;
    LayoutNode& a = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(JustifyContent::SpaceBetween), {&a, &b, &c});

    layoutIn(root, {100.0f, 50.0f});

    EXPECT_NEAR(a.frame.x, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 40.0f, kTolerance);
    EXPECT_NEAR(c.frame.x, 80.0f, kTolerance);
}

TEST(FlexEngine, JustifySpaceAround)
{
    Pool pool;
    LayoutNode& a = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(JustifyContent::SpaceAround), {&a, &b, &c});

    layoutIn(root, {100.0f, 50.0f});

    const float unit = 40.0f / 3.0f;
    EXPECT_NEAR(a.frame.x, unit * 0.5f, kTolerance);
    EXPECT_NEAR(b.frame.x, unit * 1.5f + 20.0f, kTolerance);
    EXPECT_NEAR(c.frame.x, unit * 2.5f + 40.0f, kTolerance);
}

TEST(FlexEngine, JustifySpaceEvenly)
{
    Pool pool;
    LayoutNode& a = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(JustifyContent::SpaceEvenly), {&a, &b, &c});

    layoutIn(root, {100.0f, 50.0f});

    EXPECT_NEAR(a.frame.x, 10.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 40.0f, kTolerance);
    EXPECT_NEAR(c.frame.x, 70.0f, kTolerance);
}

// --- Align ----------------------------------------------------------------

TEST(FlexEngine, AlignItemsStart)
{
    Pool pool;
    LayoutNode& a = pool.leaf(20.0f, 10.0f);
    LayoutNode& b = pool.leaf(20.0f, 30.0f);
    LayoutNode& root = pool.container(rowStyle(), {&a, &b});

    const Size size = layoutIn(root, {100.0f, 100.0f});

    EXPECT_NEAR(size.height, 30.0f, kTolerance);
    EXPECT_NEAR(a.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 0.0f, kTolerance);
}

TEST(FlexEngine, AlignItemsEnd)
{
    Pool pool;
    FlexContainerStyle style = rowStyle();
    style.alignItems = AlignItems::End;
    LayoutNode& a = pool.leaf(20.0f, 10.0f);
    LayoutNode& b = pool.leaf(20.0f, 30.0f);
    LayoutNode& root = pool.container(style, {&a, &b});

    layoutIn(root, {100.0f, 100.0f});

    // The single line fills the 100px tall viewport, so the bottom edge is 100.
    EXPECT_NEAR(a.frame.y, 90.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 70.0f, kTolerance);
}

TEST(FlexEngine, AlignItemsCenter)
{
    Pool pool;
    FlexContainerStyle style = rowStyle();
    style.alignItems = AlignItems::Center;
    LayoutNode& a = pool.leaf(20.0f, 10.0f);
    LayoutNode& b = pool.leaf(20.0f, 30.0f);
    LayoutNode& root = pool.container(style, {&a, &b});

    layoutIn(root, {100.0f, 100.0f});

    EXPECT_NEAR(a.frame.y, 45.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 35.0f, kTolerance);
}

TEST(FlexEngine, AlignItemsStretchFillsTheCrossAxis)
{
    Pool pool;
    FlexContainerStyle style = rowStyle();
    style.alignItems = AlignItems::Stretch;
    LayoutNode& a = pool.leaf(20.0f, 10.0f);
    LayoutNode& b = pool.leaf(20.0f, 30.0f);
    LayoutNode& root = pool.container(style, {&a, &b});

    layoutIn(root, {100.0f, 80.0f});

    EXPECT_NEAR(a.frame.height, 80.0f, kTolerance);
    EXPECT_NEAR(b.frame.height, 80.0f, kTolerance);
    EXPECT_NEAR(a.frame.y, 0.0f, kTolerance);
}

TEST(FlexEngine, AlignItemsBaselineUsesTheBaselineCallback)
{
    Pool pool;
    FlexContainerStyle style = rowStyle();
    style.alignItems = AlignItems::Baseline;
    LayoutNode& a = pool.leaf(20.0f, 10.0f, {}, [] { return 8.0f; });
    LayoutNode& b = pool.leaf(20.0f, 30.0f, {}, [] { return 20.0f; });
    LayoutNode& c = pool.leaf(20.0f, 12.0f); // no baseline: falls back to its height
    LayoutNode& root = pool.container(style, {&a, &b, &c});

    layoutIn(root, {100.0f, 100.0f});

    // line baseline = max(8, 20, 12) = 20
    EXPECT_NEAR(a.frame.y, 12.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(c.frame.y, 8.0f, kTolerance);
}

TEST(FlexEngine, AlignItemsBaselineFallsBackToTheCrossEnd)
{
    Pool pool;
    FlexContainerStyle style = rowStyle();
    style.alignItems = AlignItems::Baseline;
    LayoutNode& a = pool.leaf(20.0f, 10.0f);
    LayoutNode& b = pool.leaf(20.0f, 20.0f);
    LayoutNode& root = pool.container(style, {&a, &b});

    layoutIn(root, {100.0f, 100.0f});

    EXPECT_NEAR(a.frame.y, 10.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 0.0f, kTolerance);
}

TEST(FlexEngine, AlignSelfOverridesAlignItems)
{
    Pool pool;
    FlexStyle endStyle;
    endStyle.alignSelf = AlignSelf::End;
    FlexStyle centerStyle;
    centerStyle.alignSelf = AlignSelf::Center;
    FlexStyle stretchStyle;
    stretchStyle.alignSelf = AlignSelf::Stretch;

    LayoutNode& start = pool.leaf(20.0f, 10.0f);
    LayoutNode& end = pool.leaf(20.0f, 10.0f, endStyle);
    LayoutNode& center = pool.leaf(20.0f, 10.0f, centerStyle);
    LayoutNode& stretch = pool.leaf(20.0f, 10.0f, stretchStyle);
    LayoutNode& root = pool.container(rowStyle(), {&start, &end, &center, &stretch});

    layoutIn(root, {100.0f, 40.0f});

    EXPECT_NEAR(start.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(end.frame.y, 30.0f, kTolerance);
    EXPECT_NEAR(center.frame.y, 15.0f, kTolerance);
    EXPECT_NEAR(stretch.frame.height, 40.0f, kTolerance);
}

TEST(FlexEngine, AlignSelfBaseline)
{
    Pool pool;
    FlexStyle baselineStyle;
    baselineStyle.alignSelf = AlignSelf::Baseline;
    LayoutNode& text = pool.leaf(20.0f, 10.0f, baselineStyle, [] { return 8.0f; });
    LayoutNode& text2 = pool.leaf(20.0f, 20.0f, baselineStyle, [] { return 16.0f; });
    LayoutNode& root = pool.container(rowStyle(), {&text, &text2});

    layoutIn(root, {100.0f, 100.0f});

    // line baseline = 16, so the first item drops by 8.
    EXPECT_NEAR(text.frame.y, 8.0f, kTolerance);
    EXPECT_NEAR(text2.frame.y, 0.0f, kTolerance);
}

// --- Padding / margin / gap ----------------------------------------------

TEST(FlexEngine, PaddingShiftsTheContentBox)
{
    Pool pool;
    LayoutNode& item = pool.leaf(10.0f, 10.0f);
    FlexContainerStyle style = rowStyle();
    style.padding = EdgeInsets::only(2.0f, 4.0f, 6.0f, 8.0f);
    LayoutNode& root = pool.container(style, {&item});

    const Size size = layoutIn(root, {100.0f, 100.0f});

    EXPECT_NEAR(size.width, 22.0f, kTolerance);
    EXPECT_NEAR(size.height, 18.0f, kTolerance);
    expectRect(item.frame, 8.0f, 2.0f, 10.0f, 10.0f);
}

TEST(FlexEngine, AsymmetricMarginsReserveSpaceOnAllSides)
{
    Pool pool;
    FlexStyle style;
    style.margin = EdgeInsets::only(3.0f, 5.0f, 7.0f, 11.0f);
    LayoutNode& item = pool.leaf(20.0f, 10.0f, style);
    LayoutNode& root = pool.container(rowStyle(), {&item});

    const Size size = layoutIn(root, {200.0f, 200.0f});

    EXPECT_NEAR(size.width, 36.0f, kTolerance);
    EXPECT_NEAR(size.height, 20.0f, kTolerance);
    expectRect(item.frame, 11.0f, 3.0f, 20.0f, 10.0f);
}

TEST(FlexEngine, MarginOffsetsTheNextItem)
{
    Pool pool;
    FlexStyle left;
    left.margin = EdgeInsets::only(0.0f, 6.0f, 0.0f, 0.0f);
    LayoutNode& first = pool.leaf(20.0f, 10.0f, left);
    LayoutNode& second = pool.leaf(20.0f, 10.0f);
    LayoutNode& root = pool.container(rowStyle(), {&first, &second});

    layoutIn(root, {200.0f, 100.0f});

    expectRect(first.frame, 0.0f, 0.0f, 20.0f, 10.0f);
    expectRect(second.frame, 26.0f, 0.0f, 20.0f, 10.0f);
}

TEST(FlexEngine, GapAppliesBetweenItemsOnly)
{
    Pool pool;
    LayoutNode& a = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(20.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(JustifyContent::Start, 10.0f), {&a, &b, &c});

    const Size size = layoutIn(root, {300.0f, 100.0f});

    EXPECT_NEAR(size.width, 80.0f, kTolerance);
    EXPECT_NEAR(a.frame.x, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 30.0f, kTolerance);
    EXPECT_NEAR(c.frame.x, 60.0f, kTolerance);
}

// --- Min / max constraints ------------------------------------------------

TEST(FlexEngine, MinAndMaxWidthClampTheMainAxis)
{
    Pool pool;
    FlexStyle floorStyle;
    floorStyle.minWidth = 50.0f;
    FlexStyle cappedStyle;
    cappedStyle.maxWidth = 120.0f;
    LayoutNode& small = pool.leaf(20.0f, 10.0f, floorStyle);
    LayoutNode& big = pool.leaf(200.0f, 10.0f, cappedStyle);
    LayoutNode& root = pool.container(rowStyle(), {&small, &big});

    const Size size = layoutIn(root, {400.0f, 100.0f});

    EXPECT_NEAR(size.width, 170.0f, kTolerance);
    EXPECT_NEAR(small.frame.width, 50.0f, kTolerance);
    EXPECT_NEAR(big.frame.width, 120.0f, kTolerance);
}

TEST(FlexEngine, MinAndMaxHeightClampTheCrossAxis)
{
    Pool pool;
    FlexStyle cappedStyle;
    cappedStyle.maxHeight = 25.0f;
    FlexContainerStyle style = rowStyle();
    style.alignItems = AlignItems::Stretch;
    LayoutNode& item = pool.leaf(20.0f, 10.0f, cappedStyle);
    LayoutNode& root = pool.container(style, {&item});

    layoutIn(root, {100.0f, 100.0f});

    EXPECT_NEAR(item.frame.height, 25.0f, kTolerance);
}

TEST(FlexEngine, MinHeightGrowsTheCrossAxis)
{
    Pool pool;
    FlexStyle floorStyle;
    floorStyle.minHeight = 40.0f;
    LayoutNode& item = pool.leaf(20.0f, 10.0f, floorStyle);
    LayoutNode& root = pool.container(rowStyle(), {&item});

    const Size size = layoutIn(root, {100.0f, 100.0f});

    EXPECT_NEAR(size.height, 40.0f, kTolerance);
    EXPECT_NEAR(item.frame.height, 40.0f, kTolerance);
}

// --- Wrap -----------------------------------------------------------------

TEST(FlexEngine, NoWrapOverflowsOnASingleLine)
{
    Pool pool;
    LayoutNode& a = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(), {&a, &b, &c});

    const Size size = layoutIn(root, {100.0f, 50.0f});

    EXPECT_NEAR(size.width, 100.0f, kTolerance);
    EXPECT_NEAR(a.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(c.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(c.frame.x, 80.0f, kTolerance);
}

TEST(FlexEngine, WrapBreaksLinesIncludingGap)
{
    Pool pool;
    FlexContainerStyle style = rowStyle(JustifyContent::Start, 10.0f);
    style.wrap = FlexWrap::Wrap;
    LayoutNode& a = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(style, {&a, &b, &c});

    const Size size = layoutIn(root, {100.0f, 200.0f});

    // 40 + 10 + 40 = 90 fits, the third needs 140 -> second line.
    expectRect(a.frame, 0.0f, 0.0f, 40.0f, 10.0f);
    expectRect(b.frame, 50.0f, 0.0f, 40.0f, 10.0f);
    expectRect(c.frame, 0.0f, 20.0f, 40.0f, 10.0f);
    // the widest line decides the measured width
    EXPECT_NEAR(size.width, 90.0f, kTolerance);
    EXPECT_NEAR(size.height, 30.0f, kTolerance);
}

TEST(FlexEngine, WrapReverseStacksLinesFromTheCrossEnd)
{
    Pool pool;
    FlexContainerStyle style = rowStyle(JustifyContent::Start, 10.0f);
    style.wrap = FlexWrap::WrapReverse;
    LayoutNode& a = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(style, {&a, &b, &c});

    const Size size = layoutIn(root, {100.0f, 200.0f});

    EXPECT_NEAR(size.height, 30.0f, kTolerance);
    // first line is moved to the bottom, the single item line to the top
    EXPECT_NEAR(a.frame.y, 20.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 20.0f, kTolerance);
    EXPECT_NEAR(c.frame.y, 0.0f, kTolerance);
}

TEST(FlexEngine, WrapJustifiesEachLineIndependently)
{
    Pool pool;
    FlexContainerStyle style = rowStyle(JustifyContent::SpaceBetween, 0.0f);
    style.wrap = FlexWrap::Wrap;
    LayoutNode& a = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& b = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& c = pool.leaf(40.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(style, {&a, &b, &c});

    layoutIn(root, {100.0f, 200.0f});

    EXPECT_NEAR(a.frame.x, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 60.0f, kTolerance);
    // single item line: no space to distribute
    EXPECT_NEAR(c.frame.x, 0.0f, kTolerance);
}

TEST(FlexEngine, WrapDistributesGrowPerLine)
{
    Pool pool;
    FlexContainerStyle style = rowStyle();
    style.wrap = FlexWrap::Wrap;
    LayoutNode& a = pool.leaf(60.0f, 10.0f, shrinkable(1.0f));
    LayoutNode& b = pool.leaf(60.0f, 10.0f, shrinkable(1.0f));
    LayoutNode& c = pool.leaf(60.0f, 10.0f, shrinkable(1.0f));
    LayoutNode& root = pool.container(style, {&a, &b, &c});

    layoutIn(root, {100.0f, 200.0f});

    // Each line is filled on its own main axis.
    EXPECT_NEAR(a.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 10.0f, kTolerance);
    EXPECT_NEAR(c.frame.y, 20.0f, kTolerance);
    EXPECT_NEAR(a.frame.width, 100.0f, kTolerance);
}

TEST(FlexEngine, WrapAccountsForMarginsWhenBreakingLines)
{
    Pool pool;
    FlexContainerStyle style = rowStyle();
    style.wrap = FlexWrap::Wrap;
    FlexStyle marginStyle;
    marginStyle.shrink = 0.0f;
    marginStyle.margin = EdgeInsets::symmetric(0.0f, 5.0f);
    LayoutNode& a = pool.leaf(40.0f, 10.0f, marginStyle);
    LayoutNode& b = pool.leaf(40.0f, 10.0f, marginStyle);
    LayoutNode& c = pool.leaf(40.0f, 10.0f, marginStyle);
    LayoutNode& root = pool.container(style, {&a, &b, &c});

    layoutIn(root, {100.0f, 200.0f});

    // outer widths are 50 each: exactly two per line
    EXPECT_NEAR(a.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(c.frame.y, 10.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 55.0f, kTolerance);
}

// --- Nested containers ----------------------------------------------------

TEST(FlexEngine, NestedRowInColumnInRow)
{
    Pool pool;
    LayoutNode& leafA = pool.leaf(4.0f, 5.0f);
    LayoutNode& leafB = pool.leaf(4.0f, 5.0f);
    LayoutNode& innerRow = pool.container(rowStyle(), {&leafA, &leafB});

    LayoutNode& columnLeaf = pool.leaf(10.0f, 15.0f);
    LayoutNode& column =
        pool.container(columnStyle(JustifyContent::Start, 5.0f), {&innerRow, &columnLeaf});

    LayoutNode& first = pool.leaf(20.0f, 10.0f);
    LayoutNode& root = pool.container(rowStyle(), {&first, &column});

    const Size size = layoutIn(root, {100.0f, 100.0f});

    EXPECT_NEAR(size.width, 30.0f, kTolerance);
    expectRect(column.frame, 20.0f, 0.0f, 10.0f, 25.0f);
    expectRect(innerRow.frame, 20.0f, 0.0f, 8.0f, 5.0f);
    expectRect(leafA.frame, 20.0f, 0.0f, 4.0f, 5.0f);
    expectRect(leafB.frame, 24.0f, 0.0f, 4.0f, 5.0f);
    expectRect(columnLeaf.frame, 20.0f, 10.0f, 10.0f, 15.0f);
}

TEST(FlexEngine, NestedContainerStretchesRecursively)
{
    Pool pool;
    LayoutNode& inner = pool.leaf(10.0f, 10.0f);
    FlexContainerStyle innerStyle = columnStyle();
    innerStyle.alignItems = AlignItems::Stretch;
    LayoutNode& column = pool.container(innerStyle, {&inner});
    column.flex.grow = 1.0f;

    FlexContainerStyle outerStyle = rowStyle();
    outerStyle.alignItems = AlignItems::Stretch;
    LayoutNode& root = pool.container(outerStyle, {&column});

    layoutIn(root, {100.0f, 60.0f});

    // grow on the rows main axis, stretch on its cross axis
    expectRect(column.frame, 0.0f, 0.0f, 100.0f, 60.0f);
    // the column stretches its own child along *its* cross axis (width)
    expectRect(inner.frame, 0.0f, 0.0f, 100.0f, 10.0f);
}

TEST(FlexEngine, NestedContainerGrowsInsideItsParent)
{
    Pool pool;
    LayoutNode& inner = pool.leaf(50.0f, 10.0f);
    LayoutNode& nested = pool.container(rowStyle(), {&inner});
    LayoutNode& root = pool.container(rowStyle(), {&nested});

    const Size size = layoutIn(root, {200.0f, 50.0f});

    EXPECT_NEAR(size.width, 50.0f, kTolerance);
    expectRect(nested.frame, 0.0f, 0.0f, 50.0f, 10.0f);
}

TEST(FlexEngine, NestedPercentageBasisUsesTheInnerContentBox)
{
    Pool pool;
    FlexStyle percentStyle;
    percentStyle.basis = Dimension::percent(50.0f);
    percentStyle.shrink = 0.0f;
    LayoutNode& inner = pool.leaf(10.0f, 10.0f, percentStyle);
    FlexContainerStyle innerStyle = rowStyle();
    innerStyle.padding = EdgeInsets::all(10.0f);
    LayoutNode& nested = pool.container(innerStyle, {&inner});
    nested.flex.basis = Dimension::px(100.0f);
    LayoutNode& root = pool.container(rowStyle(), {&nested});

    layoutIn(root, {100.0f, 100.0f});

    // nested is 100 wide, its content box 80 -> the inner item gets 40.
    EXPECT_NEAR(nested.frame.width, 100.0f, kTolerance);
    EXPECT_NEAR(inner.frame.width, 40.0f, kTolerance);
    EXPECT_NEAR(inner.frame.x, 10.0f, kTolerance);
}

// --- Percentage / auto sizing --------------------------------------------

TEST(FlexEngine, PercentageBasisStacksWithGap)
{
    Pool pool;
    FlexStyle half;
    half.basis = Dimension::percent(50.0f);
    half.shrink = 0.0f;
    LayoutNode& a = pool.leaf(0.0f, 10.0f, half);
    LayoutNode& b = pool.leaf(0.0f, 10.0f, half);
    LayoutNode& root = pool.container(rowStyle(JustifyContent::Start, 10.0f), {&a, &b});

    layoutIn(root, {200.0f, 100.0f});

    EXPECT_NEAR(a.frame.width, 100.0f, kTolerance);
    EXPECT_NEAR(b.frame.width, 100.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 110.0f, kTolerance);
    // the second item overflows by the gap: sizes stay positive and finite
    EXPECT_TRUE(std::isfinite(b.frame.right()));
}

TEST(FlexEngine, WrapContainerInsideBoundedColumnReportsWrappedHeight)
{
    Pool pool;
    FlexContainerStyle wrapStyle = rowStyle(JustifyContent::Start, 6.0f);
    wrapStyle.wrap = FlexWrap::Wrap;
    LayoutNode& a = pool.leaf(400.0f, 20.0f, rigid());
    LayoutNode& b = pool.leaf(400.0f, 20.0f, rigid());
    LayoutNode& c = pool.leaf(400.0f, 20.0f, rigid());
    LayoutNode& wrapRow = pool.container(wrapStyle, {&a, &b, &c});

    LayoutNode& sibling = pool.leaf(200.0f, 10.0f);
    LayoutNode& root = pool.container(columnStyle(JustifyContent::Start, 8.0f), {&wrapRow, &sibling});

    const Size measured = LayoutEngine::measure(root, Constraints::loose(Size{920.0f, 600.0f}));
    LayoutEngine::arrange(root, Rect{0.0f, 0.0f, 920.0f, 600.0f});

    // 400 + 6 + 400 fits, the third item needs 1212 -> two lines of 20 plus a gap.
    EXPECT_NEAR(measured.height, 46.0f + 8.0f + 10.0f, kTolerance);
    EXPECT_NEAR(wrapRow.measuredSize.height, 46.0f, kTolerance);
    EXPECT_NEAR(wrapRow.frame.height, 46.0f, kTolerance);
    EXPECT_NEAR(a.frame.y, wrapRow.frame.y, kTolerance);
    EXPECT_NEAR(c.frame.y, wrapRow.frame.y + 26.0f, kTolerance);
    // the sibling must start strictly below the wrapped row, never overlapping it
    EXPECT_NEAR(sibling.frame.y, wrapRow.frame.bottom() + 8.0f, kTolerance);
    EXPECT_GE(sibling.frame.y, wrapRow.frame.bottom());
}

// --- Zero space and overflow ---------------------------------------------

TEST(FlexEngine, ZeroAvailableSpaceShrinksToZero)
{
    Pool pool;
    LayoutNode& a = pool.leaf(50.0f, 10.0f);
    LayoutNode& b = pool.leaf(50.0f, 10.0f);
    LayoutNode& root = pool.container(rowStyle(), {&a, &b});

    const Size size = layoutIn(root, {0.0f, 0.0f});

    EXPECT_NEAR(size.width, 0.0f, kTolerance);
    EXPECT_NEAR(size.height, 0.0f, kTolerance);
    EXPECT_NEAR(a.frame.width, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.width, 0.0f, kTolerance);
    EXPECT_NEAR(b.frame.x, 0.0f, kTolerance);
}

TEST(FlexEngine, ZeroAvailableSpaceRespectsMinWidth)
{
    Pool pool;
    FlexStyle floorStyle;
    floorStyle.minWidth = 30.0f;
    LayoutNode& item = pool.leaf(50.0f, 10.0f, floorStyle);
    LayoutNode& root = pool.container(rowStyle(), {&item});

    layoutIn(root, {0.0f, 0.0f});

    EXPECT_NEAR(item.frame.width, 30.0f, kTolerance);
    EXPECT_TRUE(std::isfinite(item.frame.x));
}

TEST(FlexEngine, OverflowingItemKeepsItsSizeAndStaysVisible)
{
    Pool pool;
    LayoutNode& item = pool.leaf(300.0f, 10.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(), {&item});

    const Size size = layoutIn(root, {100.0f, 50.0f});

    EXPECT_NEAR(size.width, 100.0f, kTolerance);
    expectRect(item.frame, 0.0f, 0.0f, 300.0f, 10.0f);
}

TEST(FlexEngine, OverflowingCrossAxisKeepsItemsInsideTheCrossStart)
{
    Pool pool;
    FlexContainerStyle containerStyle = rowStyle();
    containerStyle.alignItems = AlignItems::End;
    // minHeight forces the item above the available cross space.
    FlexStyle tallStyle = rigid();
    tallStyle.minHeight = 90.0f;
    LayoutNode& item = pool.leaf(20.0f, 90.0f, tallStyle);
    LayoutNode& root = pool.container(containerStyle, {&item});

    // Arrange into a frame that is shorter than the item: no negative offset.
    LayoutEngine::arrange(root, Rect{0.0f, 0.0f, 100.0f, 40.0f});

    EXPECT_NEAR(item.frame.y, 0.0f, kTolerance);
    EXPECT_NEAR(item.frame.height, 90.0f, kTolerance);
    EXPECT_GE(item.frame.height, 0.0f);
}

TEST(FlexEngine, BoundedCrossAxisClampsTheContentSize)
{
    Pool pool;
    // A leaf that would like to be 90 tall: the parent cross axis only offers 40.
    LayoutNode& item = pool.leaf(20.0f, 90.0f, rigid());
    LayoutNode& root = pool.container(rowStyle(), {&item});

    const Size size = layoutIn(root, {100.0f, 40.0f});

    EXPECT_NEAR(size.height, 40.0f, kTolerance);
    EXPECT_NEAR(item.frame.height, 40.0f, kTolerance);
}

TEST(FlexEngine, EmptyContainerMeasuresItsPaddingOnly)
{
    Pool pool;
    FlexContainerStyle style = rowStyle();
    style.padding = EdgeInsets::all(5.0f);
    LayoutNode& root = pool.container(style, {});

    const Size size = layoutIn(root, {100.0f, 100.0f});

    EXPECT_NEAR(size.width, 10.0f, kTolerance);
    EXPECT_NEAR(size.height, 10.0f, kTolerance);
}

TEST(FlexEngine, ExtremeInputsNeverProduceInvalidGeometry)
{
    const std::vector<Size> available = {
        {0.0f, 0.0f}, {1.0f, 1.0f}, {-50.0f, -50.0f}, {1000.0f, 1000.0f}};

    for (const Size space : available) {
        Pool pool;
        FlexStyle style;
        style.grow = 2.0f;
        style.shrink = 3.0f;
        style.basis = Dimension::percent(120.0f);
        style.minWidth = 5.0f;
        style.maxWidth = 80.0f;
        style.minHeight = 4.0f;
        style.maxHeight = 60.0f;
        style.margin = EdgeInsets::all(3.0f);
        LayoutNode& a = pool.leaf(40.0f, 20.0f, style);
        LayoutNode& b = pool.leaf(0.0f, 0.0f, shrinkable(1.0f));

        FlexContainerStyle containerStyle = rowStyle(JustifyContent::SpaceAround, 6.0f);
        containerStyle.wrap = FlexWrap::WrapReverse;
        containerStyle.padding = EdgeInsets::all(2.0f);
        LayoutNode& root = pool.container(containerStyle, {&a, &b});

        const Size size = LayoutEngine::layout(root, Constraints::loose(space));
        EXPECT_TRUE(std::isfinite(size.width));
        EXPECT_TRUE(std::isfinite(size.height));
        EXPECT_GE(size.width, 0.0f);
        EXPECT_GE(size.height, 0.0f);

        for (const LayoutNode* child : root.children) {
            EXPECT_TRUE(std::isfinite(child->frame.x));
            EXPECT_TRUE(std::isfinite(child->frame.y));
            EXPECT_TRUE(std::isfinite(child->frame.width));
            EXPECT_TRUE(std::isfinite(child->frame.height));
            EXPECT_GE(child->frame.width, 0.0f);
            EXPECT_GE(child->frame.height, 0.0f);
        }
    }
}
