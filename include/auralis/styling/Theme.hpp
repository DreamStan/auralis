#pragma once

#include "auralis/styling/Color.hpp"

namespace auralis {

/** Type scale of a theme: a font size per level, used with `Text::fontSize`. */
struct Typography {
    float display = 30.0f;
    float title = 22.0f;
    float heading = 17.0f;
    float body = 14.0f;
    float caption = 12.0f;

    bool operator==(const Typography&) const = default;
};

/**
 * Design tokens of a theme.
 *
 * Widgets never hard code colors or sizes: they read the tokens from the theme the
 * `RenderContext` carries. Six presets ship with the framework (see the static
 * factories), and `ThemeProvider` scopes a theme to a subtree.
 */
struct Theme {
    // Brand colors, with the interaction states the animations interpolate between.
    Color primary{0.26f, 0.52f, 0.96f, 1.0f};
    Color primaryHover{0.40f, 0.63f, 0.97f, 1.0f};
    Color primaryPressed{0.19f, 0.42f, 0.83f, 1.0f};
    Color onPrimary = Color::White;
    Color secondary{0.36f, 0.42f, 0.75f, 1.0f};

    // Surfaces.
    Color background = Color::White;
    Color surface{0.96f, 0.96f, 0.97f, 1.0f};
    Color surfaceVariant{0.90f, 0.91f, 0.93f, 1.0f};

    // Content.
    Color text{0.08f, 0.08f, 0.10f, 1.0f};
    Color textSecondary{0.42f, 0.44f, 0.48f, 1.0f};
    Color border{0.80f, 0.82f, 0.85f, 1.0f};
    Color shadow{0.0f, 0.0f, 0.0f, 0.24f};

    Typography typography{};

    float borderRadius = 6.0f;
    float spacing = 8.0f;
    /** Elevation of a surface (Card); overlays use a multiple of it. */
    float elevation = 2.0f;

    static Theme light();
    static Theme dark();
    static Theme materialLight();
    static Theme materialDark();
    static Theme fluentLight();
    static Theme fluentDark();

    bool operator==(const Theme&) const = default;
};

} // namespace auralis
