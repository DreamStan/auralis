#include <algorithm>
#include <utility>

#include "auralis/widgets/Slider.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

SliderWidget::SliderWidget(float min, float max) : value(std::min(min, max)), min_(min), max_(max) {}

void SliderWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<SliderWidget&>(incoming);
    min_ = next.min_;
    max_ = next.max_;
    onChange = std::move(next.onChange);
    enabled = next.enabled;
    property = std::move(next.property);
    if (property) {
        value = clampValue(property->get());
    }
    else if (next.value != declarativeValue) {
        value = clampValue(next.value);
    }
    declarativeValue = next.value;
    resubscribe();
}

void SliderWidget::resubscribe()
{
    subscription_.cancel();
    if (!property) {
        return;
    }
    subscription_ = property->subscribe([this](const float& next) {
        const float clamped = clampValue(next);
        if (clamped == value) {
            return;
        }
        value = clamped;
        detail::requestRelayout();
    });
}

float SliderWidget::clampValue(float next) const
{
    const float low = std::min(min_, max_);
    const float high = std::max(min_, max_);
    return std::clamp(next, low, high);
}

void SliderWidget::setValue(float next)
{
    const float clamped = clampValue(next);
    if (clamped == value) {
        return;
    }
    value = clamped;
    if (property) {
        property->set(value);
    }
    if (onChange) {
        onChange(value);
    }
    detail::requestRelayout();
}

Rect SliderWidget::trackRect() const
{
    const float width = std::max(0.0f, bounds().width - kKnobRadius * 2.0f);
    return Rect{bounds().x + kKnobRadius,
                bounds().y + (bounds().height - kTrackHeight) * 0.5f,
                width,
                kTrackHeight};
}

float SliderWidget::normalized() const
{
    if (max_ == min_) {
        return 0.0f;
    }
    return std::clamp((value - min_) / (max_ - min_), 0.0f, 1.0f);
}

void SliderWidget::setValueFromPointer(float x)
{
    const Rect track = trackRect();
    if (track.width <= 0.0f) {
        return;
    }
    const float t = std::clamp((x - track.x) / track.width, 0.0f, 1.0f);
    setValue(min_ + t * (max_ - min_));
}

Size SliderWidget::measure(const Constraints& constraints)
{
    return constraints.constrain(Size{constraints.isBoundedWidth() ? constraints.maxWidth : 160.0f, kHeight});
}

void SliderWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
}

void SliderWidget::paint(RenderContext& context)
{
    InputContext& input = context.input();
    const Theme& theme = context.theme();
    const InputContext::InteractionId interactionId = id().value();
    const bool hovered = enabled && input.hitTest(bounds());

    if (enabled && hovered && input.pointerPressed()) {
        dragging_ = true;
        input.setActive(interactionId);
        setValueFromPointer(input.pointerPosition().x);
    }
    else if (dragging_ && input.isPointerDown() && input.hasPointer()) {
        setValueFromPointer(input.pointerPosition().x);
    }
    if (input.pointerReleased()) {
        dragging_ = false;
        if (input.active() == interactionId) {
            input.clearActive();
        }
    }

    const Rect track = trackRect();
    const Color active = enabled ? theme.primary : theme.border;
    const Color inactive = enabled ? theme.border : theme.border.withAlpha(0.6f);

    BoxStyle background;
    background.background = inactive;
    background.borderRadius = kTrackHeight * 0.5f;
    context.renderer().drawRect(track, background);

    BoxStyle progress;
    progress.background = active;
    progress.borderRadius = kTrackHeight * 0.5f;
    context.renderer().drawRect(Rect{track.x, track.y, track.width * normalized(), track.height}, progress);

    const float knobCenterX = track.x + track.width * normalized();
    const float knobSize = kKnobRadius * 2.0f;
    BoxStyle knob;
    knob.background = enabled ? theme.background : theme.surface;
    knob.borderRadius = kKnobRadius;
    knob.borderWidth = 2.0f;
    knob.borderColor = active;
    context.renderer().drawRect(
        Rect{knobCenterX - kKnobRadius,
             bounds().y + (bounds().height - knobSize) * 0.5f,
             knobSize,
             knobSize},
        knob);
}

// Builder

Slider::Slider(float min, float max) : min_(min), max_(max), value_(min) {}

Slider& Slider::value(float value)
{
    value_ = value;
    return *this;
}

Slider& Slider::bind(Property<float>& property)
{
    property_ = property;
    value_ = property.get();
    return *this;
}

Slider& Slider::onChange(std::function<void(float)> callback)
{
    onChange_ = std::move(callback);
    return *this;
}

Slider& Slider::enabled(bool isEnabled)
{
    enabled_ = isEnabled;
    return *this;
}

Slider& Slider::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Slider::build()
{
    auto widget = std::make_unique<SliderWidget>(min_, max_);
    widget->value = widget->clampValue(value_);
    widget->declarativeValue = value_;
    widget->property = std::move(property_);
    widget->onChange = std::move(onChange_);
    widget->enabled = enabled_;
    widget->resubscribe();
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
