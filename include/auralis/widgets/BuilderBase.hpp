#pragma once

#include <optional>

#include "auralis/core/Widget.hpp"
#include "auralis/layout/EdgeInsets.hpp"
#include "auralis/layout/FlexStyle.hpp"
#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

/**
 * Gives a declarative builder its implicit conversions.
 * `Derived` provides `WidgetPtr build()`; a builder is a single use value that
 * is consumed by the conversion.
 *
 * Flex item configuration is collected as overrides and applied by `build()`, so
 * a widget that already sets its own flex properties (an `Expanded` grow factor,
 * for instance) only gets what the caller asked for.
 */
template<typename Derived>
class WidgetBuilder {
public:
    operator WidgetPtr() { return static_cast<Derived*>(this)->build(); }
    operator WidgetSlot() { return WidgetSlot(static_cast<Derived*>(this)->build()); }

    /** Replaces the whole flex item style of the built widget. */
    Derived& flexStyle(const FlexStyle& style)
    {
        baseFlex_ = style;
        return self();
    }
    Derived& margin(const EdgeInsets& value)
    {
        margin_ = value;
        return self();
    }
    Derived& margin(float all) { return margin(EdgeInsets::all(all)); }
    Derived& flexGrow(float value)
    {
        grow_ = value;
        return self();
    }
    Derived& flexShrink(float value)
    {
        shrink_ = value;
        return self();
    }
    Derived& flexBasis(Dimension value)
    {
        basis_ = value;
        return self();
    }
    Derived& alignSelf(AlignSelf value)
    {
        alignSelf_ = value;
        return self();
    }

protected:
    WidgetBuilder() = default;

    /** Applies the collected overrides to a freshly built widget. */
    void applyFlex(Widget& widget) const
    {
        FlexStyle style = widget.flexStyle();
        if (baseFlex_) {
            style = *baseFlex_;
        }
        if (grow_) {
            style.grow = *grow_;
        }
        if (shrink_) {
            style.shrink = *shrink_;
        }
        if (basis_) {
            style.basis = *basis_;
        }
        if (alignSelf_) {
            style.alignSelf = *alignSelf_;
        }
        if (margin_) {
            style.margin = *margin_;
        }
        widget.setFlexStyle(style);
    }

private:
    Derived& self() { return *static_cast<Derived*>(this); }

    std::optional<FlexStyle> baseFlex_;
    std::optional<float> grow_;
    std::optional<float> shrink_;
    std::optional<Dimension> basis_;
    std::optional<AlignSelf> alignSelf_;
    std::optional<EdgeInsets> margin_;
};

} // namespace auralis
