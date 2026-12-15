#pragma once

#include <initializer_list>
#include <string>
#include <vector>

#include "auralis/core/Widget.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Top bar of a `Scaffold`: fixed height, title on the left, actions on the right. */
class AppBar : public WidgetBuilder<AppBar> {
public:
    explicit AppBar(std::string title);

    AppBar& actions(std::initializer_list<WidgetSlot> actions);
    AppBar& actions(std::vector<WidgetSlot> actions);
    AppBar& height(float value);
    AppBar& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::string title_;
    std::vector<WidgetSlot> actions_;
    float height_ = 56.0f;
    WidgetKey key_;
};

/**
 * Page skeleton: an optional `AppBar` at the top and a body that fills the rest
 * of the available height.
 */
class Scaffold : public WidgetBuilder<Scaffold> {
public:
    Scaffold();

    Scaffold& appBar(WidgetSlot appBar);
    Scaffold& body(WidgetSlot body);
    Scaffold& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    WidgetSlot appBar_;
    WidgetSlot body_;
    WidgetKey key_;
};

} // namespace auralis
