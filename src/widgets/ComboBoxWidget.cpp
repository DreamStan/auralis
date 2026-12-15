#include <algorithm>
#include <utility>

#include "auralis/rendering/TextMetrics.hpp"
#include "auralis/widgets/ComboBox.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

namespace {

TextStyle comboStyle()
{
    TextStyle style;
    style.fontSize = 14.0f;
    return style;
}

} // namespace

ComboBoxWidget::ComboBoxWidget(std::vector<std::string> items) : items_(std::move(items)) {}

void ComboBoxWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<ComboBoxWidget&>(incoming);
    items_ = std::move(next.items_);
    onChange = std::move(next.onChange);
    enabled = next.enabled;
    property = std::move(next.property);
    if (property) {
        selectedIndex = property->get();
    }
    else if (next.selectedIndex != declarativeIndex) {
        selectedIndex = next.selectedIndex;
    }
    declarativeIndex = next.selectedIndex;
    // `expanded` is runtime state: an open dropdown stays open across a rebuild.
    resubscribe();
}

void ComboBoxWidget::resubscribe()
{
    subscription_.cancel();
    if (!property) {
        return;
    }
    subscription_ = property->subscribe([this](const int& value) {
        if (value == selectedIndex) {
            return;
        }
        selectedIndex = value;
        detail::requestRelayout();
    });
}

std::string ComboBoxWidget::selectedText() const
{
    if (selectedIndex < 0 || static_cast<std::size_t>(selectedIndex) >= items_.size()) {
        return std::string{};
    }
    return items_[static_cast<std::size_t>(selectedIndex)];
}

void ComboBoxWidget::select(int index)
{
    expanded = false;
    if (index < 0 || static_cast<std::size_t>(index) >= items_.size()) {
        return;
    }
    selectedIndex = index;
    if (property) {
        property->set(index);
    }
    if (onChange) {
        onChange(index);
    }
    detail::requestRelayout();
}

void ComboBoxWidget::setExpanded(bool value)
{
    if (expanded == value) {
        return;
    }
    expanded = value;
    detail::requestRelayout();
}

Rect ComboBoxWidget::listRect() const
{
    return Rect{bounds().x,
                bounds().bottom() + 2.0f,
                bounds().width,
                kItemHeight * static_cast<float>(items_.size())};
}

Size ComboBoxWidget::measure(const Constraints& constraints)
{
    const TextStyle style = comboStyle();
    float widest = 0.0f;
    for (const std::string& item : items_) {
        widest = std::max(widest, TextMetrics::measure(item, style).width);
    }
    const float textHeight = TextMetrics::measure("Ag", style).height;
    const Size size{widest + kPaddingX * 2.0f + 24.0f, textHeight + 16.0f};
    return constraints.constrain(size);
}

void ComboBoxWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
}

void ComboBoxWidget::paint(RenderContext& context)
{
    InputContext& input = context.input();
    const Theme& theme = context.theme();

    if (enabled && input.pointerPressed()) {
        if (input.hitTest(bounds())) {
            setExpanded(!expanded);
        }
        else if (expanded) {
            const Rect list = listRect();
            if (input.hitTest(list)) {
                const float offset = input.pointerPosition().y - list.y;
                select(static_cast<int>(offset / kItemHeight));
            }
            else {
                setExpanded(false);
            }
        }
    }
    if (expanded && input.keyPressed(static_cast<int>(Key::Escape))) {
        setExpanded(false);
    }

    BoxStyle box;
    box.background = enabled ? theme.background : theme.surface;
    box.borderRadius = theme.borderRadius;
    box.borderWidth = expanded ? 2.0f : 1.0f;
    box.borderColor = expanded ? theme.primary : theme.border;
    context.renderer().drawRect(bounds(), box);

    TextStyle style = comboStyle();
    style.color = enabled ? theme.text : theme.textSecondary;
    context.renderer().drawText(bounds().inset(0.0f, kPaddingX, 0.0f, kPaddingX), selectedText(), style);

    detail::drawDownArrow(context.renderer(),
                          Point{bounds().right() - 14.0f, bounds().y + bounds().height * 0.5f},
                          10.0f,
                          enabled ? theme.textSecondary : theme.border);

    if (!expanded) {
        return;
    }

    const Rect list = listRect();
    BoxStyle panel;
    panel.background = theme.background;
    panel.borderRadius = theme.borderRadius;
    panel.borderWidth = 1.0f;
    panel.borderColor = theme.border;
    context.renderer().drawRect(list, panel);

    const bool pointerOverList = input.hasPointer() && input.hitTest(list);
    for (std::size_t index = 0; index < items_.size(); ++index) {
        const Rect row{list.x, list.y + static_cast<float>(index) * kItemHeight, list.width, kItemHeight};
        const bool active = pointerOverList && row.contains(input.pointerPosition());
        if (active || static_cast<int>(index) == selectedIndex) {
            BoxStyle highlight;
            // `surfaceVariant` is the one highlight token that stays readable under
            // every preset: a light tint would wash out the light text of a dark theme.
            highlight.background = theme.surfaceVariant;
            context.renderer().drawRect(row.inset(2.0f, 2.0f, 2.0f, 2.0f), highlight);
        }
        TextStyle rowStyle = style;
        rowStyle.color = active || static_cast<int>(index) == selectedIndex ? theme.text : theme.textSecondary;
        context.renderer().drawText(row.inset(0.0f, kPaddingX, 0.0f, kPaddingX), items_[index], rowStyle);
    }
}

// Builder

ComboBox::ComboBox(std::vector<std::string> items) : items_(std::move(items)) {}

ComboBox& ComboBox::selectedIndex(int index)
{
    selectedIndex_ = index;
    return *this;
}

ComboBox& ComboBox::bind(Property<int>& property)
{
    property_ = property;
    selectedIndex_ = property.get();
    return *this;
}

ComboBox& ComboBox::onChange(std::function<void(int)> callback)
{
    onChange_ = std::move(callback);
    return *this;
}

ComboBox& ComboBox::enabled(bool isEnabled)
{
    enabled_ = isEnabled;
    return *this;
}

ComboBox& ComboBox::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr ComboBox::build()
{
    auto widget = std::make_unique<ComboBoxWidget>(std::move(items_));
    widget->selectedIndex = selectedIndex_;
    widget->declarativeIndex = selectedIndex_;
    widget->property = std::move(property_);
    widget->onChange = std::move(onChange_);
    widget->enabled = enabled_;
    widget->resubscribe();
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
