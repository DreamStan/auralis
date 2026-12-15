#pragma once

#include "auralis/core/Widget.hpp"
#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Fixed (or partially fixed) box, optionally wrapping a child. */
class SizedBox : public WidgetBuilder<SizedBox> {
public:
    explicit SizedBox(Dimension width = Dimension::autoValue(),
                      Dimension height = Dimension::autoValue(),
                      WidgetSlot child = WidgetSlot{});

    SizedBox& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    Dimension width_;
    Dimension height_;
    WidgetSlot child_;
    WidgetKey key_;
};

} // namespace auralis
