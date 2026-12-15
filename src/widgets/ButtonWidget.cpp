#include <algorithm>

#include "auralis/rendering/TextMetrics.hpp"
#include "widgets/WidgetsInternal.hpp"

namespace auralis {

namespace {

/** Seconds a hover or pressed transition takes; a UI feels sluggish above ~0.2 s. */
constexpr float kTransitionSeconds = 0.12f;

/** One linear step of `value` towards `target`. */
float approach(float value, float target, float deltaTime)
{
    const float step = deltaTime / kTransitionSeconds;
    if (value < target) {
        return std::min(target, value + step);
    }
    if (value > target) {
        return std::max(target, value - step);
    }
    return value;
}

} // namespace

ButtonWidget::ButtonWidget(std::string label) : label_(std::move(label)) {}

void ButtonWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<ButtonWidget&>(incoming);
    label_ = std::move(next.label_);
    onClick = std::move(next.onClick);
    onHover = std::move(next.onHover);
    enabled = next.enabled;
    // `lastHovered_`, `hoverProgress` and `pressProgress` are runtime state: they
    // keep the current hover/press look across a rebuild.
}

Size ButtonWidget::measure(const Constraints& constraints)
{
    const TextStyle style;
    const Size textSize = TextMetrics::measure(label_, style);
    const Size size{textSize.width + kPaddingX * 2.0f, textSize.height + kPaddingY * 2.0f};
    return constraints.constrain(size);
}

void ButtonWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
}

void ButtonWidget::paint(RenderContext& context)
{
    InputContext& input = context.input();
    const Theme& theme = context.theme();
    const InputContext::InteractionId interactionId = id().value();

    const bool hovered = enabled && input.hitTest(bounds());
    if (hovered) {
        input.setHot(interactionId);
    }
    if (hovered != lastHovered_) {
        lastHovered_ = hovered;
        if (onHover) {
            onHover(hovered);
        }
    }

    if (enabled && hovered && input.pointerPressed()) {
        input.setActive(interactionId);
        input.requestFocus(interactionId);
    }
    if (input.pointerReleased()) {
        const bool wasActive = input.active() == interactionId;
        if (wasActive) {
            input.clearActive();
            if (enabled && hovered && onClick) {
                onClick();
            }
        }
    }

    const bool pressed = enabled && hovered && input.active() == interactionId;

    // Small state transitions, no animation engine: one linear step per frame
    // towards the target and a frame request while the transition runs.
    const float hoverTarget = hovered ? 1.0f : 0.0f;
    const float pressTarget = pressed ? 1.0f : 0.0f;
    hoverProgress = approach(hoverProgress, hoverTarget, context.deltaTime());
    pressProgress = approach(pressProgress, pressTarget, context.deltaTime());
    if (hoverProgress != hoverTarget || pressProgress != pressTarget) {
        context.requestFrame();
    }

    Color background = theme.primary;
    if (!enabled) {
        background = theme.surface;
    }
    else {
        background = Color::lerp(theme.primary, theme.primaryHover, hoverProgress);
        background = Color::lerp(background, theme.primaryPressed, pressProgress);
    }

    BoxStyle box;
    box.background = background;
    box.borderRadius = theme.borderRadius;
    box.borderColor = theme.border;
    box.borderWidth = enabled ? 0.0f : 1.0f;
    context.renderer().drawRect(bounds(), box);

    const Rect textRect =
        bounds().inset(kPaddingY, kPaddingX, kPaddingY, kPaddingX);
    TextStyle textStyle;
    textStyle.fontSize = 14.0f;
    textStyle.color = enabled ? theme.onPrimary : theme.textSecondary;
    textStyle.align = TextAlign::Center;
    context.renderer().drawText(textRect, label_, textStyle);
}

} // namespace auralis
