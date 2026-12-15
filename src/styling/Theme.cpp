#include "auralis/styling/Theme.hpp"

namespace auralis {

// The six built-in presets (`light()`, `dark()`, Material, and Fluent).
// Every preset fills the same token set, so a widget never has
// to know which preset is active.

Theme Theme::light()
{
    Theme theme;
    theme.primary = Color{0.26f, 0.52f, 0.96f, 1.0f};
    theme.primaryHover = Color{0.40f, 0.63f, 0.97f, 1.0f};
    theme.primaryPressed = Color{0.19f, 0.42f, 0.83f, 1.0f};
    theme.onPrimary = Color::White;
    theme.secondary = Color{0.36f, 0.42f, 0.75f, 1.0f};
    theme.background = Color{1.0f, 1.0f, 1.0f, 1.0f};
    theme.surface = Color{0.96f, 0.96f, 0.97f, 1.0f};
    theme.surfaceVariant = Color{0.90f, 0.91f, 0.93f, 1.0f};
    theme.text = Color{0.08f, 0.08f, 0.10f, 1.0f};
    theme.textSecondary = Color{0.42f, 0.44f, 0.48f, 1.0f};
    theme.border = Color{0.80f, 0.82f, 0.85f, 1.0f};
    theme.shadow = Color{0.0f, 0.0f, 0.0f, 0.24f};
    theme.borderRadius = 6.0f;
    theme.spacing = 8.0f;
    theme.elevation = 4.0f;
    return theme;
}

Theme Theme::dark()
{
    Theme theme;
    theme.primary = Color{0.42f, 0.62f, 0.98f, 1.0f};
    theme.primaryHover = Color{0.55f, 0.71f, 1.0f, 1.0f};
    theme.primaryPressed = Color{0.31f, 0.48f, 0.82f, 1.0f};
    theme.onPrimary = Color{0.05f, 0.06f, 0.09f, 1.0f};
    theme.secondary = Color{0.55f, 0.60f, 0.90f, 1.0f};
    theme.background = Color{0.07f, 0.08f, 0.10f, 1.0f};
    theme.surface = Color{0.12f, 0.13f, 0.16f, 1.0f};
    theme.surfaceVariant = Color{0.17f, 0.18f, 0.22f, 1.0f};
    theme.text = Color{0.94f, 0.94f, 0.96f, 1.0f};
    theme.textSecondary = Color{0.65f, 0.67f, 0.72f, 1.0f};
    theme.border = Color{0.24f, 0.26f, 0.30f, 1.0f};
    theme.shadow = Color{0.0f, 0.0f, 0.0f, 0.55f};
    theme.borderRadius = 6.0f;
    theme.spacing = 8.0f;
    theme.elevation = 4.0f;
    return theme;
}

Theme Theme::materialLight()
{
    Theme theme;
    theme.primary = Color{0.404f, 0.314f, 0.643f, 1.0f};       // #6750A4
    theme.primaryHover = Color{0.478f, 0.388f, 0.718f, 1.0f};
    theme.primaryPressed = Color{0.333f, 0.243f, 0.573f, 1.0f};
    theme.onPrimary = Color{1.0f, 1.0f, 1.0f, 1.0f};
    theme.secondary = Color{0.384f, 0.357f, 0.443f, 1.0f};     // #625B71
    theme.background = Color{1.0f, 0.984f, 0.996f, 1.0f};      // #FFFBFE
    theme.surface = Color{1.0f, 0.984f, 0.996f, 1.0f};
    theme.surfaceVariant = Color{0.906f, 0.878f, 0.925f, 1.0f}; // #E7E0EC
    theme.text = Color{0.110f, 0.106f, 0.122f, 1.0f};          // #1C1B1F
    theme.textSecondary = Color{0.286f, 0.271f, 0.310f, 1.0f}; // #49454F
    theme.border = Color{0.792f, 0.769f, 0.816f, 1.0f};        // #CAC4D0
    theme.shadow = Color{0.0f, 0.0f, 0.0f, 0.28f};
    theme.typography.display = 32.0f;
    theme.typography.title = 24.0f;
    theme.typography.heading = 18.0f;
    theme.typography.body = 14.0f;
    theme.typography.caption = 12.0f;
    theme.borderRadius = 16.0f;
    theme.spacing = 12.0f;
    theme.elevation = 2.0f;
    return theme;
}

Theme Theme::materialDark()
{
    Theme theme;
    theme.primary = Color{0.816f, 0.737f, 1.0f, 1.0f};         // #D0BCFF
    theme.primaryHover = Color{0.878f, 0.831f, 1.0f, 1.0f};
    theme.primaryPressed = Color{0.706f, 0.612f, 0.925f, 1.0f};
    theme.onPrimary = Color{0.220f, 0.118f, 0.447f, 1.0f};     // #381E72
    theme.secondary = Color{0.800f, 0.761f, 0.863f, 1.0f};     // #CCC2DC
    theme.background = Color{0.110f, 0.106f, 0.122f, 1.0f};    // #1C1B1F
    theme.surface = Color{0.129f, 0.122f, 0.149f, 1.0f};
    theme.surfaceVariant = Color{0.286f, 0.271f, 0.310f, 1.0f}; // #49454F
    theme.text = Color{0.902f, 0.882f, 0.898f, 1.0f};          // #E6E1E5
    theme.textSecondary = Color{0.792f, 0.769f, 0.816f, 1.0f};
    theme.border = Color{0.286f, 0.271f, 0.310f, 1.0f};
    theme.shadow = Color{0.0f, 0.0f, 0.0f, 0.60f};
    theme.typography.display = 32.0f;
    theme.typography.title = 24.0f;
    theme.typography.heading = 18.0f;
    theme.typography.body = 14.0f;
    theme.typography.caption = 12.0f;
    theme.borderRadius = 16.0f;
    theme.spacing = 12.0f;
    theme.elevation = 2.0f;
    return theme;
}

Theme Theme::fluentLight()
{
    Theme theme;
    theme.primary = Color{0.0f, 0.471f, 0.831f, 1.0f};         // #0078D4
    theme.primaryHover = Color{0.055f, 0.529f, 0.886f, 1.0f};
    theme.primaryPressed = Color{0.0f, 0.400f, 0.702f, 1.0f};
    theme.onPrimary = Color{1.0f, 1.0f, 1.0f, 1.0f};
    theme.secondary = Color{0.169f, 0.533f, 0.847f, 1.0f};     // #2B88D8
    theme.background = Color{0.980f, 0.976f, 0.973f, 1.0f};    // #FAF9F8
    theme.surface = Color{1.0f, 1.0f, 1.0f, 1.0f};
    theme.surfaceVariant = Color{0.953f, 0.949f, 0.945f, 1.0f}; // #F3F2F1
    theme.text = Color{0.125f, 0.122f, 0.118f, 1.0f};          // #201F1E
    theme.textSecondary = Color{0.376f, 0.369f, 0.361f, 1.0f}; // #605E5C
    theme.border = Color{0.882f, 0.875f, 0.867f, 1.0f};        // #E1DFDD
    theme.shadow = Color{0.0f, 0.0f, 0.0f, 0.18f};
    theme.typography.display = 28.0f;
    theme.typography.title = 20.0f;
    theme.typography.heading = 16.0f;
    theme.typography.body = 13.0f;
    theme.typography.caption = 11.0f;
    theme.borderRadius = 4.0f;
    theme.spacing = 8.0f;
    theme.elevation = 2.0f;
    return theme;
}

Theme Theme::fluentDark()
{
    Theme theme;
    theme.primary = Color{0.157f, 0.600f, 0.961f, 1.0f};       // #2899F5
    theme.primaryHover = Color{0.290f, 0.678f, 0.980f, 1.0f};
    theme.primaryPressed = Color{0.110f, 0.478f, 0.800f, 1.0f};
    theme.onPrimary = Color{0.04f, 0.04f, 0.04f, 1.0f};
    theme.secondary = Color{0.400f, 0.700f, 0.980f, 1.0f};
    theme.background = Color{0.122f, 0.122f, 0.122f, 1.0f};    // #1F1F1F
    theme.surface = Color{0.145f, 0.145f, 0.145f, 1.0f};       // #252525
    theme.surfaceVariant = Color{0.176f, 0.176f, 0.176f, 1.0f};
    theme.text = Color{1.0f, 1.0f, 1.0f, 1.0f};
    theme.textSecondary = Color{0.784f, 0.776f, 0.769f, 1.0f}; // #C8C6C4
    theme.border = Color{0.247f, 0.247f, 0.247f, 1.0f};        // #3F3F3F
    theme.shadow = Color{0.0f, 0.0f, 0.0f, 0.50f};
    theme.typography.display = 28.0f;
    theme.typography.title = 20.0f;
    theme.typography.heading = 16.0f;
    theme.typography.body = 13.0f;
    theme.typography.caption = 11.0f;
    theme.borderRadius = 4.0f;
    theme.spacing = 8.0f;
    theme.elevation = 2.0f;
    return theme;
}

} // namespace auralis
