#pragma once

#include <functional>
#include <optional>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Horizontal value slider: click or drag the track to pick a value in [min, max]. */
class Slider : public WidgetBuilder<Slider> {
public:
    explicit Slider(float min = 0.0f, float max = 1.0f);

    Slider& value(float value);
    Slider& bind(Property<float>& property);
    Slider& onChange(std::function<void(float)> callback);
    Slider& enabled(bool isEnabled);
    Slider& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    float min_;
    float max_;
    float value_;
    std::optional<Property<float>> property_;
    std::function<void(float)> onChange_;
    bool enabled_ = true;
    WidgetKey key_;
};

} // namespace auralis
