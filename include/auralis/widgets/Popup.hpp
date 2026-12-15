#pragma once

#include <functional>
#include <optional>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Binding.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Lightweight floating layer anchored at an offset inside the space its parent
 * gives it. Escape or a click outside closes it and calls `onDismiss`.
 */
class Popup : public WidgetBuilder<Popup> {
public:
    explicit Popup(WidgetSlot child);

    Popup& open(bool isOpen);
    Popup& open(Property<bool>& property);
    Popup& open(Binding<bool> binding);
    Popup& position(float x, float y);
    Popup& onDismiss(std::function<void()> callback);
    Popup& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    WidgetSlot child_;
    std::optional<Property<bool>> property_;
    std::optional<Binding<bool>> binding_;
    bool open_ = false;
    float x_ = 0.0f;
    float y_ = 0.0f;
    std::function<void()> onDismiss_;
    WidgetKey key_;
};

} // namespace auralis
