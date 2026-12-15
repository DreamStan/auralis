#pragma once

#include "auralis/core/Widget.hpp"
#include "auralis/layout/EdgeInsets.hpp"
#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/styling/BoxStyle.hpp"
#include "auralis/styling/Color.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Styled box: padding, background, border and optional fixed size. */
class Container : public WidgetBuilder<Container> {
public:
    explicit Container(WidgetSlot child = WidgetSlot{});

    Container& padding(const EdgeInsets& padding);
    Container& padding(float all);
    Container& background(Color color);
    Container& borderRadius(float radius);
    Container& border(float width, Color color);
    Container& width(Dimension width);
    Container& height(Dimension height);
    Container& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    WidgetSlot child_;
    EdgeInsets padding_;
    BoxStyle box_;
    Dimension width_;
    Dimension height_;
    WidgetKey key_;
};

} // namespace auralis
