#pragma once

#include <optional>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Binding.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/styling/Theme.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Scopes a theme to a subtree: every widget below it is painted with `theme`
 * instead of the application theme, so pages can mix presets and switch at
 * runtime (bind a `Property<Theme>` and change it).
 *
 * The widget is compiled into `auralis_widgets` (it is a widget wrapper); the
 * header lives next to the theme tokens it scopes.
 */
class ThemeProvider : public WidgetBuilder<ThemeProvider> {
public:
    ThemeProvider(Theme theme, WidgetSlot child);
    /** Re-reads the property every frame: dynamic theme switching. */
    ThemeProvider(Property<Theme>& theme, WidgetSlot child);
    /** Same, from a derived binding. */
    ThemeProvider(Binding<Theme> theme, WidgetSlot child);

    ThemeProvider& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    Theme theme_;
    std::optional<Property<Theme>> property_;
    std::optional<Binding<Theme>> binding_;
    WidgetSlot child_;
    WidgetKey key_;
};

} // namespace auralis
