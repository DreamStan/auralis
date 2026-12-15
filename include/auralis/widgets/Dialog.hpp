#pragma once

#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Binding.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Modal overlay: dimmed backdrop plus a centered card with a title, the content
 * and a bottom row of actions.
 *
 * Open state may be a plain value, a `Property<bool>` (dismissal writes it back)
 * or a read only `Binding<bool>`. A closed dialog takes no layout space and paints
 * nothing; Escape or a click on the backdrop closes it and calls `onDismiss`.
 */
class Dialog : public WidgetBuilder<Dialog> {
public:
    Dialog(std::string title, WidgetSlot content);

    Dialog& open(bool isOpen);
    Dialog& open(Property<bool>& property);
    Dialog& open(Binding<bool> binding);
    Dialog& actions(std::initializer_list<WidgetSlot> actions);
    Dialog& actions(std::vector<WidgetSlot> actions);
    Dialog& onDismiss(std::function<void()> callback);
    Dialog& width(float value);
    Dialog& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::string title_;
    WidgetSlot content_;
    std::vector<WidgetSlot> actions_;
    std::optional<Property<bool>> property_;
    std::optional<Binding<bool>> binding_;
    bool open_ = false;
    std::function<void()> onDismiss_;
    float width_ = 360.0f;
    WidgetKey key_;
};

} // namespace auralis
