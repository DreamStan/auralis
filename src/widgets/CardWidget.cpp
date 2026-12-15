#include <utility>

#include "auralis/widgets/Card.hpp"
#include "auralis/widgets/Column.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

CardWidget::CardWidget(WidgetSlot child, EdgeInsets padding) : padding_(padding)
{
    // Background, radius and border default to the theme while painting.
    addChild(child.take());
}

void CardWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    const auto& next = static_cast<CardWidget&>(incoming);
    padding_ = next.padding_;
    background_ = next.background_;
    borderRadius_ = next.borderRadius_;
    borderWidth_ = next.borderWidth_;
    borderColor_ = next.borderColor_;
}

Size CardWidget::measure(const Constraints& constraints)
{
    Size childSize = Size::zero();
    if (Widget* child = firstChild()) {
        childSize = child->measure(padding_.deflate(constraints));
    }
    return constraints.constrain(
        Size{childSize.width + padding_.horizontal(), childSize.height + padding_.vertical()});
}

void CardWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    if (Widget* child = firstChild()) {
        child->arrange(padding_.deflate(bounds));
    }
}

void CardWidget::paint(RenderContext& context)
{
    const Theme& theme = context.theme();
    BoxStyle box;
    box.background = background_.value_or(theme.surface);
    box.borderRadius = borderRadius_.value_or(theme.borderRadius * 2.0f);
    box.borderWidth = borderWidth_ >= 0.0f ? borderWidth_ : 1.0f;
    box.borderColor = borderColor_.value_or(theme.border);
    // A card sits slightly above the page; overlays stack higher (see Popup).
    box.elevation = theme.elevation;
    box.shadowColor = theme.shadow;
    context.renderer().drawRect(bounds(), box);

    if (Widget* child = firstChild()) {
        child->paint(context);
    }
}

// Builder

Card::Card(WidgetSlot child)
{
    children_.push_back(std::move(child));
}

Card::Card(std::initializer_list<WidgetSlot> children) : children_(children) {}

Card::Card(std::vector<WidgetSlot> children) : children_(std::move(children)) {}

Card& Card::padding(const EdgeInsets& padding)
{
    padding_ = padding;
    return *this;
}

Card& Card::padding(float all)
{
    padding_ = EdgeInsets::all(all);
    return *this;
}

Card& Card::spacing(float gap)
{
    spacing_ = gap;
    return *this;
}

Card& Card::background(Color color)
{
    background_ = color;
    return *this;
}

Card& Card::borderRadius(float radius)
{
    borderRadius_ = radius;
    return *this;
}

Card& Card::border(float width, Color color)
{
    borderWidth_ = width;
    borderColor_ = color;
    return *this;
}

Card& Card::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Card::build()
{
    // The card body is a plain vertical column with the card's spacing.
    WidgetPtr column = Column(std::move(children_)).spacing(spacing_).build();

    auto widget = std::make_unique<CardWidget>(WidgetSlot(std::move(column)), padding_);
    widget->setBackground(background_);
    widget->setBorderRadius(borderRadius_);
    widget->setBorder(borderWidth_, borderColor_);
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
