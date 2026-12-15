#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Compact selector: shows the current item, expands a list of choices on click. */
class ComboBox : public WidgetBuilder<ComboBox> {
public:
    explicit ComboBox(std::vector<std::string> items);

    ComboBox& selectedIndex(int index);
    ComboBox& bind(Property<int>& property);
    ComboBox& onChange(std::function<void(int)> callback);
    ComboBox& enabled(bool isEnabled);
    ComboBox& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::vector<std::string> items_;
    int selectedIndex_ = -1;
    std::optional<Property<int>> property_;
    std::function<void(int)> onChange_;
    bool enabled_ = true;
    WidgetKey key_;
};

} // namespace auralis
