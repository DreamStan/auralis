#include <algorithm>
#include <utility>

#include "auralis/widgets/Stack.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

PositionedWidget::PositionedWidget(WidgetSlot child, float x, float y) : x_(x), y_(y)
{
    addChild(child.take());
}

void PositionedWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    const auto& next = static_cast<PositionedWidget&>(incoming);
    x_ = next.x_;
    y_ = next.y_;
}

Size PositionedWidget::measure(const Constraints& constraints)
{
    if (Widget* child = firstChild()) {
        return constraints.constrain(
            child->measure(Constraints{0.0f, constraints.maxWidth, 0.0f, constraints.maxHeight}));
    }
    return constraints.constrain(Size::zero());
}

void PositionedWidget::arrange(const Rect& bounds)
{
    // The stack already resolved the offset into `bounds`.
    setBounds(bounds);
    if (Widget* child = firstChild()) {
        child->arrange(bounds);
    }
}

void PositionedWidget::paint(RenderContext& context)
{
    if (Widget* child = firstChild()) {
        child->paint(context);
    }
}

void StackWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
}

Size StackWidget::measure(const Constraints& constraints)
{
    const auto& kids = children();
    childSizes_.assign(kids.size(), Size::zero());

    float width = 0.0f;
    float height = 0.0f;
    for (std::size_t index = 0; index < kids.size(); ++index) {
        Widget* child = kids[index];
        const Size childSize =
            child->measure(Constraints{0.0f, constraints.maxWidth, 0.0f, constraints.maxHeight});
        childSizes_[index] = childSize;

        float offsetX = 0.0f;
        float offsetY = 0.0f;
        if (const auto* positioned = dynamic_cast<const PositionedWidget*>(child)) {
            offsetX = positioned->offsetX();
            offsetY = positioned->offsetY();
        }
        width = std::max(width, offsetX + childSize.width);
        height = std::max(height, offsetY + childSize.height);
    }
    return constraints.constrain(Size{width, height});
}

void StackWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    const auto& kids = children();
    for (std::size_t index = 0; index < kids.size(); ++index) {
        Widget* child = kids[index];
        if (const auto* positioned = dynamic_cast<const PositionedWidget*>(child)) {
            const Size size = index < childSizes_.size() ? childSizes_[index] : Size::zero();
            child->arrange(
                Rect{bounds.x + positioned->offsetX(), bounds.y + positioned->offsetY(), size.width, size.height});
        }
        else {
            // Non positioned children fill the stack and paint in declaration order.
            child->arrange(bounds);
        }
    }
}

void StackWidget::paint(RenderContext& context)
{
    for (Widget* child : children()) {
        child->paint(context);
    }
}

// Builders

Stack::Stack(std::initializer_list<WidgetSlot> children) : Stack(std::vector<WidgetSlot>(children)) {}

Stack::Stack(std::vector<WidgetSlot> children) : children_(std::move(children)) {}

Stack& Stack::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Stack::build()
{
    auto widget = std::make_unique<StackWidget>();
    for (WidgetSlot& slot : children_) {
        widget->addChild(slot.take());
    }
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

Positioned::Positioned(WidgetSlot child, float x, float y) : child_(child.take()), x_(x), y_(y) {}

Positioned& Positioned::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Positioned::build()
{
    auto widget = std::make_unique<PositionedWidget>(std::move(child_), x_, y_);
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
