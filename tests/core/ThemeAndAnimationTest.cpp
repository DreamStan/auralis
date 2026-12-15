// Phase 6: design tokens, presets, ThemeProvider scoping and the hover/press
// transitions. Headless, no BUI/ImGui.
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "auralis/auralis.hpp"
#include "support/MockRenderer.hpp"

using namespace auralis;
using auralis::test::Harness;

namespace {

float luminance(const Color& color)
{
    return 0.2126f * color.r + 0.7152f * color.g + 0.0722f * color.b;
}

/** Background of the last rectangle drawn, i.e. what the widget painted now. */
Color lastRectColor(const Harness& harness)
{
    return harness.renderer.rects.empty() ? Color{} : harness.renderer.rects.back().style.background;
}

const std::vector<Theme>& presets()
{
    static const std::vector<Theme> all{
        Theme::light(),
        Theme::dark(),
        Theme::materialLight(),
        Theme::materialDark(),
        Theme::fluentLight(),
        Theme::fluentDark(),
    };
    return all;
}

} // namespace

TEST(ThemeAndAnimation, ColorLerpClampsAndInterpolates)
{
    const Color black{0.0f, 0.0f, 0.0f, 0.0f};
    const Color white{1.0f, 1.0f, 1.0f, 1.0f};

    EXPECT_EQ(Color::lerp(black, white, 0.0f), black);
    EXPECT_EQ(Color::lerp(black, white, 1.0f), white);
    EXPECT_EQ(Color::lerp(black, white, -2.0f), black); // clamped below
    EXPECT_EQ(Color::lerp(black, white, 7.0f), white);  // clamped above

    const Color middle = Color::lerp(black, white, 0.5f);
    EXPECT_FLOAT_EQ(middle.r, 0.5f);
    EXPECT_FLOAT_EQ(middle.g, 0.5f);
    EXPECT_FLOAT_EQ(middle.b, 0.5f);
    EXPECT_FLOAT_EQ(middle.a, 0.5f);

    // Off-centre weights and interpolating a color with itself.
    const Color quarter = Color::lerp(Color::Black, Color::White, 0.25f);
    EXPECT_FLOAT_EQ(quarter.r, 0.25f);
    const Color same{0.3f, 0.4f, 0.5f, 0.6f};
    EXPECT_EQ(Color::lerp(same, same, 0.7f), same);

    // Alpha is interpolated too, which is what the shadow fade uses.
    const Color faded = Color::lerp(Color::Transparent, Color{0.0f, 0.0f, 0.0f, 0.8f}, 0.5f);
    EXPECT_FLOAT_EQ(faded.a, 0.4f);
}

TEST(ThemeAndAnimation, AllPresetsFillTheSameTokenSet)
{
    for (const Theme& theme : presets()) {
        // Every surface and text token must be usable as is.
        EXPECT_FLOAT_EQ(theme.background.a, 1.0f);
        EXPECT_FLOAT_EQ(theme.surface.a, 1.0f);
        EXPECT_FLOAT_EQ(theme.surfaceVariant.a, 1.0f);
        EXPECT_FLOAT_EQ(theme.text.a, 1.0f);
        EXPECT_FLOAT_EQ(theme.textSecondary.a, 1.0f);
        EXPECT_FLOAT_EQ(theme.border.a, 1.0f);
        EXPECT_FLOAT_EQ(theme.onPrimary.a, 1.0f);
        EXPECT_GT(theme.shadow.a, 0.0f);

        // Readable text on the page and on a surface.
        EXPECT_GT(std::abs(luminance(theme.text) - luminance(theme.background)), 0.3f);
        EXPECT_GT(std::abs(luminance(theme.text) - luminance(theme.surface)), 0.3f);
        EXPECT_GT(std::abs(luminance(theme.textSecondary) - luminance(theme.background)), 0.15f);

        // Interaction states are distinct from the base color.
        EXPECT_NE(theme.primaryHover, theme.primary);
        EXPECT_NE(theme.primaryPressed, theme.primary);
        EXPECT_GT(luminance(theme.primaryHover), luminance(theme.primary));
        EXPECT_LT(luminance(theme.primaryPressed), luminance(theme.primary));
        EXPECT_NE(theme.primary, theme.background);
        EXPECT_NE(theme.primary, theme.surface);

        // Geometry and type scale.
        EXPECT_GT(theme.borderRadius, 0.0f);
        EXPECT_GT(theme.spacing, 0.0f);
        EXPECT_GT(theme.elevation, 0.0f);
        EXPECT_GT(theme.typography.body, 0.0f);
        EXPECT_GT(theme.typography.display, theme.typography.title);
        EXPECT_GT(theme.typography.title, theme.typography.heading);
        EXPECT_GT(theme.typography.heading, theme.typography.body);
        EXPECT_GT(theme.typography.body, theme.typography.caption);
    }
}

TEST(ThemeAndAnimation, PresetsDifferFromEachOther)
{
    const std::vector<Theme>& all = presets();

    // Pairwise distinct: no preset is a copy of another.
    for (std::size_t left = 0; left < all.size(); ++left) {
        for (std::size_t right = left + 1; right < all.size(); ++right) {
            EXPECT_NE(all[left], all[right]) << "presets " << left << " and " << right;
        }
    }

    // Light presets are bright, dark presets are dark.
    EXPECT_GT(luminance(Theme::light().background), 0.9f);
    EXPECT_LT(luminance(Theme::dark().background), 0.2f);
    EXPECT_GT(luminance(Theme::materialLight().background), 0.9f);
    EXPECT_LT(luminance(Theme::materialDark().background), 0.2f);
    EXPECT_GT(luminance(Theme::fluentLight().background), 0.9f);
    EXPECT_LT(luminance(Theme::fluentDark().background), 0.3f);

    // The design systems are recognisably different, not just recolored defaults.
    EXPECT_NE(Theme::materialLight().primary, Theme::fluentLight().primary);
    EXPECT_NE(Theme::materialLight().primary, Theme::light().primary);
    EXPECT_GT(Theme::materialLight().borderRadius, Theme::light().borderRadius);
    EXPECT_LT(Theme::fluentLight().borderRadius, Theme::light().borderRadius);
    EXPECT_GT(Theme::materialLight().typography.display, Theme::fluentLight().typography.display);
}

TEST(ThemeAndAnimation, ThemeProviderScopesAndNests)
{
    Harness harness(Column({
                               Card(Text("app")),
                               ThemeProvider(Theme::dark(), Card(Text("dark"))),
                               ThemeProvider(
                                   Theme::dark(),
                                   ThemeProvider(Theme::materialLight(), Card(Text("material")))),
                           })
                        .spacing(8.0f)
                        .build());
    harness.frame(Size{320.0f, 300.0f});

    ASSERT_EQ(harness.renderer.rects.size(), 3u);
    // Outside the provider: the application theme.
    EXPECT_EQ(harness.renderer.rects[0].style.background, Theme::light().surface);
    // Inside: the scoped theme.
    EXPECT_EQ(harness.renderer.rects[1].style.background, Theme::dark().surface);
    // The innermost provider wins over the one above it.
    EXPECT_EQ(harness.renderer.rects[2].style.background, Theme::materialLight().surface);
}

TEST(ThemeAndAnimation, ThemeProviderFollowsAProperty)
{
    Property<Theme> theme{Theme::light()};
    Harness harness(ThemeProvider(theme, Card(Text("scoped"))).build());

    harness.frame(Size{240.0f, 160.0f});
    ASSERT_FALSE(harness.renderer.rects.empty());
    EXPECT_EQ(lastRectColor(harness), Theme::light().surface);
    EXPECT_EQ(harness.renderer.texts.back().style.color, Theme::light().text);

    theme.set(Theme::fluentDark());
    harness.frame(Size{240.0f, 160.0f});
    EXPECT_EQ(lastRectColor(harness), Theme::fluentDark().surface);
    // The card content follows too: text tokens come from the same theme.
    EXPECT_EQ(harness.renderer.texts.back().style.color, Theme::fluentDark().text);
}

TEST(ThemeAndAnimation, ThemeProviderFollowsABinding)
{
    Property<int> index{0};
    Binding<Theme> theme = index.binding().map(
        [](int value) { return value == 0 ? Theme::light() : Theme::materialDark(); });
    Harness harness(ThemeProvider(theme, Card(Text("bound"))).build());

    harness.frame(Size{240.0f, 160.0f});
    EXPECT_EQ(lastRectColor(harness), Theme::light().surface);

    index.set(1);
    harness.frame(Size{240.0f, 160.0f});
    EXPECT_EQ(lastRectColor(harness), Theme::materialDark().surface);
}

TEST(ThemeAndAnimation, ButtonHoverTransitionConvergesAndStopsRequestingFrames)
{
    Harness harness(Button("Go").build());
    const Size viewport{200.0f, 60.0f};
    const Color normal = Theme::light().primary;
    const Color hover = Theme::light().primaryHover;
    const Point inside{100.0f, 30.0f};

    harness.frame(viewport);
    EXPECT_EQ(lastRectColor(harness), normal);
    EXPECT_EQ(harness.frameRequests, 0); // idle: nothing to animate

    // One hover frame: the color is part way, and another frame was requested.
    harness.moveTo(inside);
    const Color afterOneFrame = lastRectColor(harness);
    EXPECT_GT(harness.frameRequests, 0);
    EXPECT_GT(afterOneFrame.r, normal.r);
    EXPECT_LT(afterOneFrame.r, hover.r);

    for (int frame = 0; frame < 12; ++frame) {
        harness.moveTo(inside);
    }
    EXPECT_EQ(lastRectColor(harness), hover);

    // Converged: no more frames are requested while nothing changes.
    harness.frameRequests = 0;
    harness.moveTo(inside);
    EXPECT_EQ(harness.frameRequests, 0);
    EXPECT_EQ(lastRectColor(harness), hover);

    // Leaving falls back smoothly to the resting color.
    harness.frameRequests = 0;
    harness.moveTo(Point{-10.0f, -10.0f});
    EXPECT_GT(harness.frameRequests, 0);
    EXPECT_NE(lastRectColor(harness), hover);
    for (int frame = 0; frame < 12; ++frame) {
        harness.moveTo(Point{-10.0f, -10.0f});
    }
    EXPECT_EQ(lastRectColor(harness), normal);
}

TEST(ThemeAndAnimation, ButtonPressedTransitionConverges)
{
    Harness harness(Button("Go").build());
    const Size viewport{200.0f, 60.0f};
    const Point inside{100.0f, 30.0f};

    harness.frame(viewport);
    harness.press(inside);
    // Holding the button: repeated frames without a new press edge.
    for (int frame = 0; frame < 12; ++frame) {
        harness.press(inside);
    }
    EXPECT_EQ(lastRectColor(harness), Theme::light().primaryPressed);

    harness.release(inside);
    for (int frame = 0; frame < 12; ++frame) {
        harness.moveTo(inside);
    }
    // Released but still hovered: back to the hover color, not the resting one.
    EXPECT_EQ(lastRectColor(harness), Theme::light().primaryHover);
}

TEST(ThemeAndAnimation, DarkControlWellsFollowTheTheme)
{
    const Theme dark = Theme::materialDark();
    Harness harness(ThemeProvider(dark,
                                  Column({
                                      TextField().text("hello"),
                                      ComboBox({"One", "Two"}),
                                      Checkbox("Enable notifications"),
                                      RadioButton("Pick me"),
                                      Slider(0.0f, 1.0f).value(0.5f),
                                  })
                                      .spacing(dark.spacing))
                       .build());
    harness.frame(Size{320.0f, 260.0f});

    // No control may paint a hard coded white well: that would put light text on a
    // white fill and make a dark theme unreadable.
    ASSERT_FALSE(harness.renderer.rects.empty());
    for (const auto& draw : harness.renderer.rects) {
        EXPECT_NE(draw.style.background, Color::White) << "hard coded white control background";
    }

    // Control text comes from the theme's text token, not the light default black.
    ASSERT_FALSE(harness.renderer.texts.empty());
    for (const auto& draw : harness.renderer.texts) {
        EXPECT_EQ(draw.style.color, dark.text);
    }
}

TEST(ThemeAndAnimation, CardHasDefaultPaddingAndShadow)
{
    Harness harness(Card(Text("panel")).build());
    harness.frame(Size{400.0f, 300.0f});

    Widget* card = harness.tree.root();
    Widget* content = card->children().front();
    EXPECT_FLOAT_EQ(content->bounds().x, 16.0f);
    EXPECT_FLOAT_EQ(content->bounds().y, 16.0f);
    EXPECT_FLOAT_EQ(content->bounds().width, 400.0f - 32.0f);
    EXPECT_FLOAT_EQ(content->bounds().height, 300.0f - 32.0f);

    ASSERT_FALSE(harness.renderer.rects.empty());
    const BoxStyle& style = harness.renderer.rects.front().style;
    EXPECT_EQ(style.background, Theme::light().surface);
    EXPECT_GT(style.elevation, 0.0f);
    EXPECT_EQ(style.shadowColor, Theme::light().shadow);
    EXPECT_TRUE(style.hasShadow());
}
