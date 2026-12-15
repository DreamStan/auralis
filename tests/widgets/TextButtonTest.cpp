#include <gtest/gtest.h>

#include <vector>

#include "auralis/auralis.hpp"
#include "support/MockRenderer.hpp"

using namespace auralis;
using auralis::test::Harness;

TEST(Text, PaintsTextWithStyle)
{
    Harness harness(Text("Hello").fontSize(20.0f).bold().color(Color::Red).align(TextAlign::Center));

    harness.frame(Size{200.0f, 60.0f});

    ASSERT_EQ(harness.renderer.texts.size(), 1u);
    const auto& draw = harness.renderer.texts[0];
    EXPECT_EQ(draw.text, "Hello");
    EXPECT_FLOAT_EQ(draw.style.fontSize, 20.0f);
    EXPECT_EQ(draw.style.fontWeight, FontWeight::Bold);
    EXPECT_EQ(draw.style.color, Color::Red);
    EXPECT_EQ(draw.style.align, TextAlign::Center);
    EXPECT_EQ(draw.rect, harness.tree.root()->bounds());
}

TEST(Text, MeasureUsesTextMetrics)
{
    const WidgetPtr text = Text("abcd").fontSize(10.0f).build();
    const Size size = text->measure(Constraints::unbounded());
    EXPECT_FLOAT_EQ(size.width, 4.0f * 10.0f * 0.55f);
    EXPECT_FLOAT_EQ(size.height, 12.5f);
}

TEST(Text, MeasureRespectsConstraints)
{
    const WidgetPtr text = Text("abcdefghij").fontSize(20.0f).build();
    const Size size = text->measure(Constraints{0.0f, 40.0f, 0.0f, 10.0f});
    EXPECT_FLOAT_EQ(size.width, 40.0f);
    EXPECT_FLOAT_EQ(size.height, 10.0f);
}

TEST(Button, PaintsBackgroundAndLabel)
{
    Harness harness(Button("OK"));

    harness.frame(Size{200.0f, 50.0f});

    ASSERT_EQ(harness.renderer.rects.size(), 1u);
    EXPECT_EQ(harness.renderer.rects[0].rect, harness.tree.root()->bounds());
    EXPECT_EQ(harness.renderer.rects[0].style.background, Theme::light().primary);

    ASSERT_EQ(harness.renderer.texts.size(), 1u);
    EXPECT_EQ(harness.renderer.texts[0].text, "OK");
    EXPECT_EQ(harness.renderer.texts[0].style.align, TextAlign::Center);
}

TEST(Button, ClickInvokesCallback)
{
    int clicks = 0;
    Harness harness(Button("OK").onClick([&clicks] { ++clicks; }));

    harness.frame(Size{200.0f, 50.0f});
    EXPECT_EQ(clicks, 0);

    const WidgetId buttonId = harness.tree.root()->id();

    harness.press(Point{100.0f, 25.0f});
    EXPECT_EQ(clicks, 0);
    EXPECT_EQ(harness.input.active(), buttonId.value());
    EXPECT_EQ(harness.input.hot(), buttonId.value());
    EXPECT_EQ(harness.input.focused(), buttonId.value());

    harness.release(Point{100.0f, 25.0f});
    EXPECT_EQ(clicks, 1);
    EXPECT_EQ(harness.input.active(), 0u);

    harness.click(Point{100.0f, 25.0f});
    EXPECT_EQ(clicks, 2);
}

TEST(Button, NoClickWhenReleasedOutside)
{
    int clicks = 0;
    Harness harness(Button("OK").onClick([&clicks] { ++clicks; }));

    harness.frame(Size{200.0f, 50.0f});
    harness.press(Point{100.0f, 25.0f});
    harness.release(Point{300.0f, 300.0f});

    EXPECT_EQ(clicks, 0);
}

TEST(Button, NoClickWhenPressedOutside)
{
    int clicks = 0;
    Harness harness(Button("OK").onClick([&clicks] { ++clicks; }));

    harness.frame(Size{200.0f, 50.0f});
    harness.press(Point{500.0f, 500.0f});
    harness.release(Point{100.0f, 25.0f});

    EXPECT_EQ(clicks, 0);
}

TEST(Button, HoverCallbackReportsTransitions)
{
    std::vector<bool> states;
    Harness harness(Button("OK").onHover([&states](bool hovered) { states.push_back(hovered); }));

    harness.frame(Size{200.0f, 50.0f});
    EXPECT_TRUE(states.empty());

    harness.moveTo(Point{100.0f, 25.0f});
    ASSERT_EQ(states.size(), 1u);
    EXPECT_TRUE(states[0]);

    harness.moveTo(Point{120.0f, 30.0f});
    EXPECT_EQ(states.size(), 1u);

    harness.moveTo(Point{400.0f, 400.0f});
    ASSERT_EQ(states.size(), 2u);
    EXPECT_FALSE(states[1]);
}

TEST(Button, DisabledIgnoresPointer)
{
    int clicks = 0;
    std::vector<bool> states;
    Harness harness(Button("OK")
                        .enabled(false)
                        .onClick([&clicks] { ++clicks; })
                        .onHover([&states](bool hovered) { states.push_back(hovered); }));

    harness.frame(Size{200.0f, 50.0f});
    harness.click(Point{100.0f, 25.0f});

    EXPECT_EQ(clicks, 0);
    EXPECT_TRUE(states.empty());
    EXPECT_EQ(harness.input.active(), 0u);
    EXPECT_EQ(harness.renderer.rects[0].style.background, Theme::light().surface);
    EXPECT_FLOAT_EQ(harness.renderer.rects[0].style.borderWidth, 1.0f);
}
