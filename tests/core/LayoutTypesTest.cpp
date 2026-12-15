#include <gtest/gtest.h>

#include "auralis/auralis.hpp"

using namespace auralis;

TEST(Size, Basics)
{
    const Size size{30.0f, 40.0f};
    EXPECT_FLOAT_EQ(size.width, 30.0f);
    EXPECT_FLOAT_EQ(size.height, 40.0f);
    EXPECT_TRUE(Size::zero().isEmpty());
    EXPECT_FALSE(size.isEmpty());
}

TEST(Rect, GeometryHelpers)
{
    const Rect rect{10.0f, 20.0f, 100.0f, 50.0f};
    EXPECT_FLOAT_EQ(rect.right(), 110.0f);
    EXPECT_FLOAT_EQ(rect.bottom(), 70.0f);
    EXPECT_FLOAT_EQ(rect.center().x, 60.0f);
    EXPECT_FLOAT_EQ(rect.center().y, 45.0f);
    EXPECT_TRUE(rect.contains(10.0f, 20.0f));
    EXPECT_TRUE(rect.contains(Point{110.0f, 70.0f}));
    EXPECT_FALSE(rect.contains(9.0f, 20.0f));
    EXPECT_FALSE(rect.contains(60.0f, 71.0f));
}

TEST(Rect, InsetAndTranslate)
{
    const Rect rect{0.0f, 0.0f, 100.0f, 100.0f};
    const Rect inset = rect.inset(10.0f, 20.0f, 30.0f, 40.0f);
    EXPECT_FLOAT_EQ(inset.x, 40.0f);
    EXPECT_FLOAT_EQ(inset.y, 10.0f);
    EXPECT_FLOAT_EQ(inset.width, 40.0f);
    EXPECT_FLOAT_EQ(inset.height, 60.0f);

    const Rect translated = rect.translated(5.0f, -5.0f);
    EXPECT_FLOAT_EQ(translated.x, 5.0f);
    EXPECT_FLOAT_EQ(translated.y, -5.0f);
    EXPECT_FLOAT_EQ(translated.width, 100.0f);
}

TEST(Constraints, Factories)
{
    const Constraints tight = Constraints::tight(Size{50.0f, 30.0f});
    EXPECT_FLOAT_EQ(tight.minWidth, 50.0f);
    EXPECT_FLOAT_EQ(tight.maxWidth, 50.0f);
    EXPECT_TRUE(tight.isTightWidth());

    const Constraints loose = Constraints::loose(Size{50.0f, 30.0f});
    EXPECT_FLOAT_EQ(loose.minWidth, 0.0f);
    EXPECT_FLOAT_EQ(loose.maxWidth, 50.0f);
    EXPECT_FALSE(loose.isTightWidth());

    const Constraints unbounded = Constraints::unbounded();
    EXPECT_FALSE(unbounded.isBoundedWidth());
    EXPECT_FALSE(unbounded.isBoundedHeight());
}

TEST(Constraints, ConstrainClamps)
{
    const Constraints constraints{10.0f, 100.0f, 5.0f, 50.0f};
    const Size clamped = constraints.constrain(Size{200.0f, 1.0f});
    EXPECT_FLOAT_EQ(clamped.width, 100.0f);
    EXPECT_FLOAT_EQ(clamped.height, 5.0f);
    EXPECT_FLOAT_EQ(constraints.constrainWidth(0.0f), 10.0f);
    EXPECT_FLOAT_EQ(constraints.constrainHeight(42.0f), 42.0f);
}

TEST(EdgeInsets, Factories)
{
    EXPECT_EQ(EdgeInsets::all(4.0f), (EdgeInsets{4.0f, 4.0f, 4.0f, 4.0f}));
    EXPECT_EQ(EdgeInsets::symmetric(2.0f, 6.0f), (EdgeInsets{2.0f, 6.0f, 2.0f, 6.0f}));
    EXPECT_EQ(EdgeInsets::only(1.0f, 0.0f, 3.0f, 0.0f), (EdgeInsets{1.0f, 0.0f, 3.0f, 0.0f}));
    EXPECT_FLOAT_EQ(EdgeInsets::symmetric(2.0f, 6.0f).horizontal(), 12.0f);
    EXPECT_FLOAT_EQ(EdgeInsets::symmetric(2.0f, 6.0f).vertical(), 4.0f);
    EXPECT_TRUE(EdgeInsets{}.isZero());
}

TEST(EdgeInsets, DeflateRectAndConstraints)
{
    const EdgeInsets padding = EdgeInsets::all(8.0f);
    const Rect content = padding.deflate(Rect{0.0f, 0.0f, 100.0f, 50.0f});
    EXPECT_FLOAT_EQ(content.x, 8.0f);
    EXPECT_FLOAT_EQ(content.y, 8.0f);
    EXPECT_FLOAT_EQ(content.width, 84.0f);
    EXPECT_FLOAT_EQ(content.height, 34.0f);

    const Rect inflated = padding.inflate(content);
    EXPECT_FLOAT_EQ(inflated.width, 100.0f);
    EXPECT_FLOAT_EQ(inflated.height, 50.0f);

    const Constraints inner = padding.deflate(Constraints::loose(Size{100.0f, 50.0f}));
    EXPECT_FLOAT_EQ(inner.maxWidth, 84.0f);
    EXPECT_FLOAT_EQ(inner.maxHeight, 34.0f);
    EXPECT_FLOAT_EQ(padding.deflate(Constraints::loose(Size{4.0f, 4.0f})).maxWidth, 0.0f);
}

TEST(Dimension, Variants)
{
    EXPECT_TRUE(Dimension::autoValue().isAuto());
    EXPECT_FLOAT_EQ(Dimension::px(24.0f).resolveOr(100.0f, 0.0f), 24.0f);
    EXPECT_FLOAT_EQ(Dimension::percent(50.0f).resolveOr(100.0f, 0.0f), 50.0f);
    EXPECT_FLOAT_EQ(Dimension::percent(50.0f).resolveOr(kInfinity, 7.0f), 7.0f);
    EXPECT_FLOAT_EQ(Dimension::autoValue().resolveOr(100.0f, 7.0f), 7.0f);
    EXPECT_FLOAT_EQ(Dimension(30.0f).resolveOr(100.0f, 0.0f), 30.0f);
}
