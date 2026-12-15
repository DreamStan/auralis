#pragma once

#include <functional>
#include <string>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Round option button.
 *
 * Standalone with `.selected(bool)` + `.onSelect`, or — the usual case — one of a
 * group bound to a shared property: `RadioButton("A").bind(choice, 0)`.
 * Selecting an option writes its value to the group, so the other buttons of the
 * group deselect themselves.
 */
class RadioButton : public WidgetBuilder<RadioButton> {
public:
    explicit RadioButton(std::string label);

    RadioButton& selected(bool value);
    RadioButton& onSelect(std::function<void()> callback);
    RadioButton& enabled(bool isEnabled);
    RadioButton& key(WidgetKey widgetKey);

    /** Joins the radio group held by `group`, representing `value`. */
    template<typename T>
    RadioButton& bind(Property<T>& group, T value)
    {
        selectedProvider_ = [group, value]() { return group.get() == value; };
        selectAction_ = [group, value]() mutable { group.set(value); };
        return *this;
    }

    WidgetPtr build();

private:
    std::string label_;
    bool selected_ = false;
    std::function<bool()> selectedProvider_;
    std::function<void()> selectAction_;
    std::function<void()> onSelect_;
    bool enabled_ = true;
    WidgetKey key_;
};

} // namespace auralis
