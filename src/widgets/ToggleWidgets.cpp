#include <algorithm>
#include <utility>

#include "auralis/rendering/TextMetrics.hpp"
#include "auralis/widgets/Checkbox.hpp"
#include "auralis/widgets/RadioButton.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

namespace {

TextStyle toggleStyle()
{
    TextStyle style;
    style.fontSize = 14.0f;
    return style;
}

} // namespace

CheckboxWidget::CheckboxWidget(std::string label) : label_(std::move(label)) {}

void CheckboxWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<CheckboxWidget&>(incoming);
    label_ = std::move(next.label_);
    onChange = std::move(next.onChange);
    enabled = next.enabled;
    property = std::move(next.property);
    if (property) {
        checked = property->get();
    }
    else if (next.checked != declarativeChecked) {
        checked = next.checked;
    }
    declarativeChecked = next.checked;
    resubscribe();
}

void CheckboxWidget::resubscribe()
{
    subscription_.cancel();
    if (!property) {
        return;
    }
    subscription_ = property->subscribe([this](const bool& value) {
        if (value == checked) {
            return;
        }
        checked = value;
        detail::requestRelayout();
    });
}

void CheckboxWidget::setChecked(bool value)
{
    checked = value;
    if (property) {
        property->set(value);
    }
    if (onChange) {
        onChange(value);
    }
    detail::requestRelayout();
}

Size CheckboxWidget::measure(const Constraints& constraints)
{
    const Size labelSize = TextMetrics::measure(label_, toggleStyle());
    return constraints.constrain(Size{kBoxSize + kGap + labelSize.width,
                                      std::max(kBoxSize, labelSize.height)});
}

void CheckboxWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
}

void CheckboxWidget::paint(RenderContext& context)
{
    InputContext& input = context.input();
    const Theme& theme = context.theme();

    if (enabled && input.hitTest(bounds()) && input.pointerPressed()) {
        setChecked(!checked);
    }

    const float boxTop = bounds().y + (bounds().height - kBoxSize) * 0.5f;
    const Rect box{bounds().x, boxTop, kBoxSize, kBoxSize};

    BoxStyle style;
    style.borderRadius = 3.0f;
    style.borderWidth = checked ? 0.0f : 1.0f;
    style.borderColor = enabled ? theme.border : theme.border.withAlpha(0.5f);
    style.background = checked ? (enabled ? theme.primary : theme.border) : theme.background;
    context.renderer().drawRect(box, style);

    if (checked) {
        // `onPrimary` is the token meant to sit on a primary fill; it is dark for
        // presets whose primary color is light.
        detail::drawCheckMark(context.renderer(), box, theme.onPrimary);
    }

    TextStyle textStyle = toggleStyle();
    textStyle.color = enabled ? theme.text : theme.textSecondary;
    context.renderer().drawText(Rect{box.right() + kGap, bounds().y, std::max(0.0f, bounds().width - kBoxSize - kGap), bounds().height},
                                label_,
                                textStyle);
}

// Builder

Checkbox::Checkbox(std::string label) : label_(std::move(label)) {}

Checkbox& Checkbox::checked(bool value)
{
    checked_ = value;
    return *this;
}

Checkbox& Checkbox::bind(Property<bool>& property)
{
    property_ = property;
    checked_ = property.get();
    return *this;
}

Checkbox& Checkbox::onChange(std::function<void(bool)> callback)
{
    onChange_ = std::move(callback);
    return *this;
}

Checkbox& Checkbox::enabled(bool isEnabled)
{
    enabled_ = isEnabled;
    return *this;
}

Checkbox& Checkbox::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Checkbox::build()
{
    auto widget = std::make_unique<CheckboxWidget>(std::move(label_));
    widget->checked = checked_;
    widget->declarativeChecked = checked_;
    widget->property = std::move(property_);
    widget->onChange = std::move(onChange_);
    widget->enabled = enabled_;
    widget->resubscribe();
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

RadioButtonWidget::RadioButtonWidget(std::string label) : label_(std::move(label)) {}

void RadioButtonWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<RadioButtonWidget&>(incoming);
    label_ = std::move(next.label_);
    selectedProvider = std::move(next.selectedProvider);
    selectAction = std::move(next.selectAction);
    onSelect = std::move(next.onSelect);
    // A standalone radio keeps the state a click produced.
    if (next.selected != declarativeSelected && !selectedProvider) {
        selected = next.selected;
    }
    declarativeSelected = next.selected;
    enabled = next.enabled;
}

Size RadioButtonWidget::measure(const Constraints& constraints)
{
    const Size labelSize = TextMetrics::measure(label_, toggleStyle());
    return constraints.constrain(Size{kDotSize + kGap + labelSize.width,
                                      std::max(kDotSize, labelSize.height)});
}

void RadioButtonWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
}

void RadioButtonWidget::paint(RenderContext& context)
{
    InputContext& input = context.input();
    const Theme& theme = context.theme();

    if (enabled && input.hitTest(bounds()) && input.pointerPressed()) {
        selected = true;
        if (selectAction) {
            selectAction();
        }
        if (onSelect) {
            onSelect();
        }
        detail::requestRelayout();
    }

    const bool isOn = isSelected();
    const float dotTop = bounds().y + (bounds().height - kDotSize) * 0.5f;
    const Rect dot{bounds().x, dotTop, kDotSize, kDotSize};

    BoxStyle ring;
    ring.borderRadius = kDotSize * 0.5f;
    ring.borderWidth = isOn ? 2.0f : 1.0f;
    ring.borderColor = isOn ? theme.primary : (enabled ? theme.border : theme.border.withAlpha(0.5f));
    ring.background = theme.background;
    context.renderer().drawRect(dot, ring);

    if (isOn) {
        BoxStyle inner;
        inner.background = enabled ? theme.primary : theme.border;
        inner.borderRadius = kDotSize * 0.25f;
        const float inset = kDotSize * 0.25f;
        context.renderer().drawRect(dot.inset(inset, inset, inset, inset), inner);
    }

    TextStyle textStyle = toggleStyle();
    textStyle.color = enabled ? theme.text : theme.textSecondary;
    context.renderer().drawText(Rect{dot.right() + kGap, bounds().y, std::max(0.0f, bounds().width - kDotSize - kGap), bounds().height},
                                label_,
                                textStyle);
}

// Builder

RadioButton::RadioButton(std::string label) : label_(std::move(label)) {}

RadioButton& RadioButton::selected(bool value)
{
    selected_ = value;
    return *this;
}

RadioButton& RadioButton::onSelect(std::function<void()> callback)
{
    onSelect_ = std::move(callback);
    return *this;
}

RadioButton& RadioButton::enabled(bool isEnabled)
{
    enabled_ = isEnabled;
    return *this;
}

RadioButton& RadioButton::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr RadioButton::build()
{
    auto widget = std::make_unique<RadioButtonWidget>(std::move(label_));
    widget->selected = selected_;
    widget->declarativeSelected = selected_;
    widget->selectedProvider = std::move(selectedProvider_);
    widget->selectAction = std::move(selectAction_);
    widget->onSelect = std::move(onSelect_);
    widget->enabled = enabled_;
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
