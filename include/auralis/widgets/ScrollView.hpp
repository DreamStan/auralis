#pragma once

#include "auralis/core/Widget.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Vertically scrollable viewport around one child.
 *
 * The wheel scrolls while the pointer is over the viewport, the visible part is
 * clipped, a thin scrollbar appears when the content does not fit, and the scroll
 * offset survives a reconcile.
 */
class ScrollView : public WidgetBuilder<ScrollView> {
public:
    explicit ScrollView(WidgetSlot child);

    ScrollView& scrollSpeed(float pixelsPerNotch);
    ScrollView& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    WidgetSlot child_;
    float scrollSpeed_ = 40.0f;
    WidgetKey key_;
};

} // namespace auralis
