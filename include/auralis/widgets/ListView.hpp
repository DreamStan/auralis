#pragma once

#include <cstddef>
#include <functional>

#include "auralis/core/Widget.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Virtualized vertical list of fixed height rows.
 *
 * `itemBuilder` is only called for the rows inside the viewport, so a list of
 * 10,000 entries builds and paints the same handful of widgets as a list of ten.
 * Rows of the visible window are reused while scrolling.
 */
class ListView : public WidgetBuilder<ListView> {
public:
    ListView(std::size_t itemCount, float itemHeight, std::function<WidgetPtr(std::size_t)> itemBuilder);

    ListView& scrollSpeed(float pixelsPerNotch);
    ListView& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::size_t itemCount_;
    float itemHeight_;
    std::function<WidgetPtr(std::size_t)> itemBuilder_;
    float scrollSpeed_ = 40.0f;
    WidgetKey key_;
};

} // namespace auralis
