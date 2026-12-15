#include <gtest/gtest.h>

#include "auralis/auralis.hpp"
#include "support/MockRenderer.hpp"

using namespace auralis;
using auralis::test::Harness;

TEST(BoxWidgets, PaddingAddsInsets)
{
    const WidgetPtr box = Padding(SizedBox(40, 20), 8.0f).build();
    const Size size = box->measure(Constraints::loose(Size{100.0f, 100.0f}));

    EXPECT_FLOAT_EQ(size.width, 56.0f);
    EXPECT_FLOAT_EQ(size.height, 36.0f);

    box->arrange(Rect{0.0f, 0.0f, 56.0f, 36.0f});
    const auto& child = box->children().front();
    EXPECT_FLOAT_EQ(child->bounds().x, 8.0f);
    EXPECT_FLOAT_EQ(child->bounds().y, 8.0f);
    EXPECT_FLOAT_EQ(child->bounds().width, 40.0f);
    EXPECT_FLOAT_EQ(child->bounds().height, 20.0f);
}

TEST(BoxWidgets, PaddingWithEdgeInsets)
{
    const WidgetPtr box =
        Padding(SizedBox(10, 10), EdgeInsets::symmetric(2.0f, 6.0f)).build();
    const Size size = box->measure(Constraints::loose(Size{100.0f, 100.0f}));
    EXPECT_FLOAT_EQ(size.width, 22.0f);
    EXPECT_FLOAT_EQ(size.height, 14.0f);
}

TEST(BoxWidgets, CenterPlacesChildInTheMiddle)
{
    const WidgetPtr box = Center(SizedBox(40, 20)).build();
    const Size size = box->measure(Constraints::loose(Size{200.0f, 100.0f}));
    EXPECT_FLOAT_EQ(size.width, 40.0f);
    EXPECT_FLOAT_EQ(size.height, 20.0f);

    box->arrange(Rect{0.0f, 0.0f, 200.0f, 100.0f});
    const auto& child = box->children().front();
    EXPECT_FLOAT_EQ(child->bounds().x, 80.0f);
    EXPECT_FLOAT_EQ(child->bounds().y, 40.0f);
}

TEST(BoxWidgets, SizedBoxUsesFixedSize)
{
    const WidgetPtr box = SizedBox(30, 40).build();
    const Size size = box->measure(Constraints::loose(Size{100.0f, 100.0f}));
    EXPECT_FLOAT_EQ(size.width, 30.0f);
    EXPECT_FLOAT_EQ(size.height, 40.0f);
}

TEST(BoxWidgets, SizedBoxWithAutoAxisWrapsChild)
{
    const WidgetPtr box = SizedBox(Dimension::autoValue(), Dimension::autoValue(), SizedBox(12, 16)).build();
    const Size size = box->measure(Constraints::loose(Size{100.0f, 100.0f}));
    EXPECT_FLOAT_EQ(size.width, 12.0f);
    EXPECT_FLOAT_EQ(size.height, 16.0f);
}

TEST(BoxWidgets, SizedBoxSupportsPercent)
{
    const WidgetPtr box = SizedBox(Dimension::percent(50.0f), 10.0f).build();
    const Size size = box->measure(Constraints::loose(Size{200.0f, 100.0f}));
    EXPECT_FLOAT_EQ(size.width, 100.0f);
}

TEST(BoxWidgets, ContainerAppliesPaddingAndBackground)
{
    Harness harness(Container(SizedBox(10, 10)).padding(4.0f).background(Color::Red).borderRadius(3.0f));

    harness.frame(Size{100.0f, 100.0f});

    Widget* root = harness.tree.root();
    ASSERT_EQ(harness.renderer.rects.size(), 1u);
    EXPECT_EQ(harness.renderer.rects[0].rect, root->bounds());
    EXPECT_EQ(harness.renderer.rects[0].style.background, Color::Red);
    EXPECT_FLOAT_EQ(harness.renderer.rects[0].style.borderRadius, 3.0f);

    // The child fills the padding box.
    const auto& child = root->children().front();
    EXPECT_EQ(child->bounds(), (Rect{4.0f, 4.0f, 92.0f, 92.0f}));
}

TEST(BoxWidgets, ContainerBorder)
{
    const WidgetPtr box = Container().border(2.0f, Color::Black).width(50.0f).height(20.0f).build();
    const Size size = box->measure(Constraints::loose(Size{100.0f, 100.0f}));
    EXPECT_FLOAT_EQ(size.width, 50.0f);
    EXPECT_FLOAT_EQ(size.height, 20.0f);

    Theme theme = Theme::light();
    auralis::test::MockRenderer renderer;
    InputContext input;
    RenderContext context{renderer, theme, input};
    box->arrange(Rect{0.0f, 0.0f, 50.0f, 20.0f});
    box->paint(context);

    ASSERT_EQ(renderer.rects.size(), 1u);
    EXPECT_FLOAT_EQ(renderer.rects[0].style.borderWidth, 2.0f);
    EXPECT_EQ(renderer.rects[0].style.borderColor, Color::Black);
}

TEST(BoxWidgets, ContainerWithoutStyleDrawsNothing)
{
    Harness harness(Container(Text("x")));

    harness.frame(Size{100.0f, 100.0f});

    EXPECT_TRUE(harness.renderer.rects.empty());
    EXPECT_EQ(harness.renderer.texts.size(), 1u);
}

TEST(BoxWidgets, ContainerFixedWidthWins)
{
    const WidgetPtr box =
        Container(SizedBox(10, 10)).padding(5.0f).width(80.0f).build();
    const Size size = box->measure(Constraints::loose(Size{200.0f, 200.0f}));
    EXPECT_FLOAT_EQ(size.width, 80.0f);
    EXPECT_FLOAT_EQ(size.height, 20.0f);
}

TEST(BoxWidgets, SpacerWithoutContentMeasuresZero)
{
    const WidgetPtr box = Spacer(2.0f).build();
    const Size size = box->measure(Constraints::loose(Size{100.0f, 100.0f}));
    EXPECT_FLOAT_EQ(size.width, 0.0f);
    EXPECT_FLOAT_EQ(size.height, 0.0f);
    EXPECT_FLOAT_EQ(box->flexStyle().grow, 2.0f);
}
