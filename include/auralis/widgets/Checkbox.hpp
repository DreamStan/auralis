#pragma once

#include <functional>
#include <optional>
#include <string>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Box with a label that toggles between checked and unchecked when clicked. */
class Checkbox : public WidgetBuilder<Checkbox> {
public:
    explicit Checkbox(std::string label);

    Checkbox& checked(bool value);
    Checkbox& bind(Property<bool>& property);
    Checkbox& onChange(std::function<void(bool)> callback);
    Checkbox& enabled(bool isEnabled);
    Checkbox& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::string label_;
    bool checked_ = false;
    std::optional<Property<bool>> property_;
    std::function<void(bool)> onChange_;
    bool enabled_ = true;
    WidgetKey key_;
};

} // namespace auralis
