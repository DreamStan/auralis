#pragma once

#include <functional>
#include <string>

#include "auralis/core/Widget.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Clickable button. Interaction state lives in `InputContext`. */
class Button : public WidgetBuilder<Button> {
public:
    explicit Button(std::string label);

    Button& onClick(std::function<void()> callback);
    Button& onHover(std::function<void(bool)> callback);
    Button& enabled(bool isEnabled);
    Button& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::string label_;
    std::function<void()> onClick_;
    std::function<void(bool)> onHover_;
    bool enabled_ = true;
    WidgetKey key_;
};

} // namespace auralis
