#include <gtest/gtest.h>

#include <stdexcept>

#include "auralis/auralis.hpp"

using namespace auralis;

TEST(Color, FloatConstructor)
{
    const Color color{0.25f, 0.5f, 0.75f};
    EXPECT_FLOAT_EQ(color.r, 0.25f);
    EXPECT_FLOAT_EQ(color.g, 0.5f);
    EXPECT_FLOAT_EQ(color.b, 0.75f);
    EXPECT_FLOAT_EQ(color.a, 1.0f);
}

TEST(Color, HexRgb)
{
    const Color color{"#FF8000"};
    EXPECT_FLOAT_EQ(color.r, 1.0f);
    EXPECT_FLOAT_EQ(color.g, 128.0f / 255.0f);
    EXPECT_FLOAT_EQ(color.b, 0.0f);
    EXPECT_FLOAT_EQ(color.a, 1.0f);
}

TEST(Color, HexWithAlphaAndWithoutHash)
{
    const Color color{"11223344"};
    EXPECT_FLOAT_EQ(color.r, 0x11 / 255.0f);
    EXPECT_FLOAT_EQ(color.g, 0x22 / 255.0f);
    EXPECT_FLOAT_EQ(color.b, 0x33 / 255.0f);
    EXPECT_FLOAT_EQ(color.a, 0x44 / 255.0f);
}

TEST(Color, LowerCaseHex)
{
    const Color color{"#abcdef"};
    EXPECT_FLOAT_EQ(color.r, 0xab / 255.0f);
    EXPECT_FLOAT_EQ(color.g, 0xcd / 255.0f);
    EXPECT_FLOAT_EQ(color.b, 0xef / 255.0f);
}

TEST(Color, InvalidHexThrows)
{
    EXPECT_THROW(Color("#FFF"), std::invalid_argument);
    EXPECT_THROW(Color("#GGGGGG"), std::invalid_argument);
}

TEST(Color, ConstantsAndHelpers)
{
    EXPECT_EQ(Color::White, Color(1.0f, 1.0f, 1.0f, 1.0f));
    EXPECT_EQ(Color::Black, Color(0.0f, 0.0f, 0.0f, 1.0f));
    EXPECT_TRUE(Color::Transparent.isTransparent());
    EXPECT_FLOAT_EQ(Color::Red.withAlpha(0.5f).a, 0.5f);
    EXPECT_GT(Color(0.2f, 0.2f, 0.2f).lighter(0.5f).r, 0.2f);
    EXPECT_LT(Color(0.2f, 0.2f, 0.2f).darker(0.5f).r, 0.2f);
}

TEST(TextStyle, Defaults)
{
    const TextStyle style;
    EXPECT_FLOAT_EQ(style.fontSize, 14.0f);
    EXPECT_EQ(style.fontWeight, FontWeight::Normal);
    EXPECT_EQ(style.align, TextAlign::Left);
}

TEST(BoxStyle, Flags)
{
    BoxStyle box;
    EXPECT_FALSE(box.hasBackground());
    EXPECT_FALSE(box.hasBorder());
    box.background = Color::Red;
    EXPECT_TRUE(box.hasBackground());
    box.borderWidth = 1.0f;
    EXPECT_FALSE(box.hasBorder());
    box.borderColor = Color::Black;
    EXPECT_TRUE(box.hasBorder());
}

TEST(Theme, LightAndDarkDiffer)
{
    const Theme light = Theme::light();
    const Theme dark = Theme::dark();

    EXPECT_NE(light.background, dark.background);
    EXPECT_NE(light.text, dark.text);
    EXPECT_GT(light.borderRadius, 0.0f);
    EXPECT_GT(light.spacing, 0.0f);
    EXPECT_EQ(light, Theme::light());
}
