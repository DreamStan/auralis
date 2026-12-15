#pragma once

#include "auralis/core/Widget.hpp"
#include "auralis/layout/EdgeInsets.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Insets its child by the given edge distances. */
class Padding : public WidgetBuilder<Padding> {
public:
    Padding(WidgetSlot child, const EdgeInsets& padding);
    Padding(WidgetSlot child, float padding);

    Padding& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    WidgetSlot child_;
    EdgeInsets padding_;
    WidgetKey key_;
};

} // namespace auralis
