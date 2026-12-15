#include <algorithm>
#include <utility>

#include "auralis/widgets/Card.hpp"
#include "auralis/widgets/Column.hpp"
#include "auralis/widgets/Dialog.hpp"
#include "auralis/widgets/Popup.hpp"
#include "auralis/widgets/Row.hpp"
#include "auralis/widgets/Text.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

DialogWidget::DialogWidget(WidgetSlot card, float width) : preferredWidth(width)
{
    addChild(card.take());
}

void DialogWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<DialogWidget&>(incoming);
    openState.adopt(next.openState);
    onDismiss = std::move(next.onDismiss);
    preferredWidth = next.preferredWidth;
    resubscribe();
}

void DialogWidget::resubscribe()
{
    subscription_.cancel();
    if (!openState.binding || !openState.binding->valid()) {
        return;
    }
    subscription_ = openState.binding->subscribe([](const bool&) { detail::requestRelayout(); });
}

void DialogWidget::dismiss()
{
    openState.close();
    if (onDismiss) {
        onDismiss();
    }
    detail::requestRelayout();
}

Size DialogWidget::measure(const Constraints& constraints)
{
    Widget* card = firstChild();
    if (!card) {
        cardSize_ = Size::zero();
        return constraints.constrain(Size::zero());
    }
    const float width = constraints.isBoundedWidth() ? std::min(preferredWidth, constraints.maxWidth)
                                                      : preferredWidth;
    cardSize_ = card->measure(Constraints{width, width, 0.0f, constraints.maxHeight});
    // An overlay never takes part in the parent's layout.
    return constraints.constrain(Size::zero());
}

Rect DialogWidget::cardRect() const
{
    return Rect{bounds().x + (bounds().width - cardSize_.width) * 0.5f,
                bounds().y + (bounds().height - cardSize_.height) * 0.5f,
                cardSize_.width,
                cardSize_.height};
}

void DialogWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    if (Widget* card = firstChild()) {
        card->arrange(cardRect());
    }
}

void DialogWidget::paint(RenderContext& context)
{
    if (!openState.isOpen()) {
        return;
    }

    InputContext& input = context.input();
    if (input.keyPressed(static_cast<int>(Key::Escape))) {
        dismiss();
        return;
    }
    if (input.pointerPressed() && input.hasPointer() && !cardRect().contains(input.pointerPosition())) {
        // Click on the backdrop.
        dismiss();
        return;
    }

    BoxStyle backdrop;
    backdrop.background = Color{0.0f, 0.0f, 0.0f, kBackdropAlpha};
    context.renderer().drawRect(bounds(), backdrop);

    if (Widget* card = firstChild()) {
        card->paint(context);
    }
}

// Builder

Dialog::Dialog(std::string title, WidgetSlot content) : title_(std::move(title)), content_(content.take()) {}

Dialog& Dialog::open(bool isOpen)
{
    open_ = isOpen;
    return *this;
}

Dialog& Dialog::open(Property<bool>& property)
{
    property_ = property;
    return *this;
}

Dialog& Dialog::open(Binding<bool> binding)
{
    binding_ = std::move(binding);
    return *this;
}

Dialog& Dialog::actions(std::initializer_list<WidgetSlot> actions)
{
    actions_.assign(actions.begin(), actions.end());
    return *this;
}

Dialog& Dialog::actions(std::vector<WidgetSlot> actions)
{
    actions_ = std::move(actions);
    return *this;
}

Dialog& Dialog::onDismiss(std::function<void()> callback)
{
    onDismiss_ = std::move(callback);
    return *this;
}

Dialog& Dialog::width(float value)
{
    width_ = value;
    return *this;
}

Dialog& Dialog::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Dialog::build()
{
    std::vector<WidgetSlot> rows;
    rows.push_back(Text(title_).fontSize(18).bold());
    rows.push_back(std::move(content_));
    if (!actions_.empty()) {
        rows.push_back(Row(std::move(actions_)).spacing(8).justify(JustifyContent::End));
    }

    WidgetPtr card = Card(std::move(rows)).padding(20).spacing(12).build();

    auto widget = std::make_unique<DialogWidget>(WidgetSlot(std::move(card)), width_);
    widget->openState.property = std::move(property_);
    widget->openState.binding = std::move(binding_);
    widget->openState.direct = open_;
    widget->openState.declarative = open_;
    widget->onDismiss = std::move(onDismiss_);
    widget->resubscribe();
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

PopupWidget::PopupWidget(WidgetSlot child)
{
    addChild(child.take());
}

void PopupWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<PopupWidget&>(incoming);
    openState.adopt(next.openState);
    onDismiss = std::move(next.onDismiss);
    offsetX = next.offsetX;
    offsetY = next.offsetY;
    resubscribe();
}

void PopupWidget::resubscribe()
{
    subscription_.cancel();
    if (!openState.binding || !openState.binding->valid()) {
        return;
    }
    subscription_ = openState.binding->subscribe([](const bool&) { detail::requestRelayout(); });
}

void PopupWidget::dismiss()
{
    openState.close();
    if (onDismiss) {
        onDismiss();
    }
    detail::requestRelayout();
}

Size PopupWidget::measure(const Constraints& constraints)
{
    if (Widget* child = firstChild()) {
        childSize_ = child->measure(Constraints{0.0f, constraints.maxWidth, 0.0f, constraints.maxHeight});
    }
    else {
        childSize_ = Size::zero();
    }
    // A popup is an overlay: it claims no space in the parent's layout.
    return constraints.constrain(Size::zero());
}

void PopupWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    if (Widget* child = firstChild()) {
        child->arrange(Rect{bounds.x + offsetX, bounds.y + offsetY, childSize_.width, childSize_.height});
    }
}

void PopupWidget::paint(RenderContext& context)
{
    if (!openState.isOpen()) {
        return;
    }

    InputContext& input = context.input();
    const Rect content{bounds().x + offsetX, bounds().y + offsetY, childSize_.width, childSize_.height};

    if (input.keyPressed(static_cast<int>(Key::Escape))) {
        dismiss();
        return;
    }
    if (input.pointerPressed() && input.hasPointer() && !content.contains(input.pointerPosition())) {
        dismiss();
        return;
    }

    const Theme& theme = context.theme();
    BoxStyle shadow;
    shadow.elevation = theme.elevation * 4.0f;
    shadow.shadowColor = theme.shadow;
    shadow.borderRadius = theme.borderRadius * 2.0f;
    context.renderer().drawRect(content, shadow);

    if (Widget* child = firstChild()) {
        child->paint(context);
    }
}

// Builder

Popup::Popup(WidgetSlot child) : child_(child.take()) {}

Popup& Popup::open(bool isOpen)
{
    open_ = isOpen;
    return *this;
}

Popup& Popup::open(Property<bool>& property)
{
    property_ = property;
    return *this;
}

Popup& Popup::open(Binding<bool> binding)
{
    binding_ = std::move(binding);
    return *this;
}

Popup& Popup::position(float x, float y)
{
    x_ = x;
    y_ = y;
    return *this;
}

Popup& Popup::onDismiss(std::function<void()> callback)
{
    onDismiss_ = std::move(callback);
    return *this;
}

Popup& Popup::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Popup::build()
{
    auto widget = std::make_unique<PopupWidget>(std::move(child_));
    widget->openState.property = std::move(property_);
    widget->openState.binding = std::move(binding_);
    widget->openState.direct = open_;
    widget->openState.declarative = open_;
    widget->offsetX = x_;
    widget->offsetY = y_;
    widget->onDismiss = std::move(onDismiss_);
    widget->resubscribe();
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
