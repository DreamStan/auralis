#pragma once

#include <functional>
#include <optional>
#include <string>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Single line text input.
 *
 * Direct value mode (`.text`) and reactive mode (`.bind(Property<std::string>&)`)
 * that stays in sync in both directions. Clicking focuses the field, clicking
 * anywhere else blurs it; the focused field consumes text input, Backspace,
 * Left/Right/Home/End and Enter.
 */
class TextField : public WidgetBuilder<TextField> {
public:
    TextField();
    explicit TextField(std::string text);

    TextField& text(std::string value);
    TextField& placeholder(std::string value);
    TextField& bind(Property<std::string>& property);
    TextField& onChange(std::function<void(const std::string&)> callback);
    TextField& onSubmit(std::function<void(const std::string&)> callback);
    TextField& enabled(bool isEnabled);
    TextField& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::string text_;
    std::string placeholder_;
    std::optional<Property<std::string>> property_;
    std::function<void(const std::string&)> onChange_;
    std::function<void(const std::string&)> onSubmit_;
    bool enabled_ = true;
    WidgetKey key_;
};

} // namespace auralis
