#include <gtest/gtest.h>

#include "auralis/auralis.hpp"

using namespace auralis;

namespace {
const Rect kRect{10.0f, 10.0f, 100.0f, 50.0f};
}

TEST(InputContext, HitTestNeedsAKnownPointer)
{
    InputContext input;
    EXPECT_FALSE(input.hasPointer());
    EXPECT_FALSE(input.hitTest(kRect));

    input.setPointerPosition(50.0f, 20.0f);
    EXPECT_TRUE(input.hasPointer());
    EXPECT_TRUE(input.hitTest(kRect));

    input.setPointerPosition(5.0f, 20.0f);
    EXPECT_FALSE(input.hitTest(kRect));

    input.clearPointer();
    EXPECT_FALSE(input.hitTest(kRect));
}

TEST(InputContext, PressAndReleaseAreFrameEdges)
{
    InputContext input;

    input.beginFrame();
    EXPECT_FALSE(input.pointerPressed());
    EXPECT_FALSE(input.pointerReleased());

    input.setPointerDown(true);
    EXPECT_TRUE(input.isPointerDown());
    EXPECT_TRUE(input.pointerPressed());
    EXPECT_FALSE(input.pointerReleased());

    input.beginFrame();
    EXPECT_TRUE(input.isPointerDown());
    EXPECT_FALSE(input.pointerPressed());

    input.setPointerDown(false);
    EXPECT_FALSE(input.isPointerDown());
    EXPECT_TRUE(input.pointerReleased());
    EXPECT_FALSE(input.pointerPressed());

    input.beginFrame();
    EXPECT_FALSE(input.pointerReleased());
}

TEST(InputContext, ButtonsAreTrackedIndependently)
{
    InputContext input;
    input.setPointerDown(true, 0);
    input.setPointerDown(true, 2);
    EXPECT_TRUE(input.isPointerDown(0));
    EXPECT_FALSE(input.isPointerDown(1));
    EXPECT_TRUE(input.isPointerDown(2));
    input.setPointerDown(false, 0);
    EXPECT_FALSE(input.isPointerDown(0));
    EXPECT_TRUE(input.isPointerDown(2));
}

TEST(InputContext, HotActiveAndFocusBookkeeping)
{
    InputContext input;
    EXPECT_EQ(input.hot(), 0u);
    EXPECT_EQ(input.active(), 0u);
    EXPECT_EQ(input.focused(), 0u);

    input.setHot(7);
    input.setActive(7);
    input.requestFocus(7);

    EXPECT_EQ(input.hot(), 7u);
    EXPECT_EQ(input.active(), 7u);
    EXPECT_TRUE(input.isFocused(7));
    EXPECT_FALSE(input.isFocused(8));
    EXPECT_FALSE(input.isFocused(0));

    input.clearActive();
    input.clearFocus();
    EXPECT_EQ(input.active(), 0u);
    EXPECT_FALSE(input.isFocused(7));

    input.setHot(9);
    input.beginFrame();
    EXPECT_EQ(input.hot(), 0u);
}

TEST(InputContext, WheelAndTextInputAreFrameScoped)
{
    InputContext input;

    input.beginFrame();
    EXPECT_FLOAT_EQ(input.scrollX(), 0.0f);
    EXPECT_FLOAT_EQ(input.scrollY(), 0.0f);
    EXPECT_TRUE(input.textInput().empty());

    input.setScroll(1.5f, -2.0f);
    input.appendTextInput("a");
    input.appendTextInput("é");
    EXPECT_FLOAT_EQ(input.scrollX(), 1.5f);
    EXPECT_FLOAT_EQ(input.scrollY(), -2.0f);
    EXPECT_EQ(input.textInput(), "aé");

    input.beginFrame();
    EXPECT_FLOAT_EQ(input.scrollX(), 0.0f);
    EXPECT_FLOAT_EQ(input.scrollY(), 0.0f);
    EXPECT_TRUE(input.textInput().empty());
}

TEST(InputContext, KeyboardEdges)
{
    InputContext input;

    input.setKeyDown(65, true, true, false, false);
    EXPECT_TRUE(input.isKeyDown(65));
    EXPECT_TRUE(input.keyPressed(65));
    EXPECT_FALSE(input.keyReleased(65));
    ASSERT_EQ(input.keyEvents().size(), 1u);
    EXPECT_TRUE(input.keyEvents()[0].shift);

    input.beginFrame();
    EXPECT_TRUE(input.isKeyDown(65));
    EXPECT_TRUE(input.keyEvents().empty());

    input.setKeyDown(65, true);
    EXPECT_TRUE(input.keyEvents().empty());

    input.setKeyDown(65, false);
    EXPECT_FALSE(input.isKeyDown(65));
    EXPECT_TRUE(input.keyReleased(65));
}
