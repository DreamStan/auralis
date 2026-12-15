#include "widgets/WidgetsInternal.hpp"

namespace auralis {

ExpandedWidget::ExpandedWidget(WidgetSlot child, float flex)
{
    flexStyle().grow = flex;
    addChild(child.take());
}

Size ExpandedWidget::measure(const Constraints& constraints)
{
    Widget* child = firstChild();
    if (!child) {
        return constraints.constrain(Size::zero());
    }
    return constraints.constrain(child->measure(constraints));
}

void ExpandedWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    if (Widget* child = firstChild()) {
        child->arrange(bounds);
    }
}

void ExpandedWidget::paint(RenderContext& context)
{
    if (Widget* child = firstChild()) {
        child->paint(context);
    }
}

PaddingWidget::PaddingWidget(WidgetSlot child, EdgeInsets padding) : padding_(padding)
{
    addChild(child.take());
}

void PaddingWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    padding_ = static_cast<PaddingWidget&>(incoming).padding_;
}

Size PaddingWidget::measure(const Constraints& constraints)
{
    Size childSize = Size::zero();
    if (Widget* child = firstChild()) {
        childSize = child->measure(padding_.deflate(constraints));
    }
    return constraints.constrain(Size{childSize.width + padding_.horizontal(),
                                      childSize.height + padding_.vertical()});
}

void PaddingWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    if (Widget* child = firstChild()) {
        child->arrange(padding_.deflate(bounds));
    }
}

void PaddingWidget::paint(RenderContext& context)
{
    if (Widget* child = firstChild()) {
        child->paint(context);
    }
}

CenterWidget::CenterWidget(WidgetSlot child)
{
    addChild(child.take());
}

Size CenterWidget::measure(const Constraints& constraints)
{
    if (Widget* child = firstChild()) {
        childSize_ = child->measure(Constraints{0.0f, constraints.maxWidth, 0.0f, constraints.maxHeight});
    }
    else {
        childSize_ = Size::zero();
    }
    return constraints.constrain(childSize_);
}

void CenterWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    Widget* child = firstChild();
    if (!child) {
        return;
    }
    child->arrange(Rect{bounds.x + (bounds.width - childSize_.width) * 0.5f,
                        bounds.y + (bounds.height - childSize_.height) * 0.5f,
                        childSize_.width,
                        childSize_.height});
}

void CenterWidget::paint(RenderContext& context)
{
    if (Widget* child = firstChild()) {
        child->paint(context);
    }
}

SizedBoxWidget::SizedBoxWidget(Dimension width, Dimension height, WidgetSlot child)
    : width_(width), height_(height)
{
    addChild(child.take());
}

void SizedBoxWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<SizedBoxWidget&>(incoming);
    width_ = next.width_;
    height_ = next.height_;
}

Size SizedBoxWidget::measure(const Constraints& constraints)
{
    float minWidth = constraints.minWidth;
    float maxWidth = constraints.maxWidth;
    float minHeight = constraints.minHeight;
    float maxHeight = constraints.maxHeight;

    if (!width_.isAuto()) {
        minWidth = maxWidth = width_.resolveOr(constraints.maxWidth, 0.0f);
    }
    if (!height_.isAuto()) {
        minHeight = maxHeight = height_.resolveOr(constraints.maxHeight, 0.0f);
    }

    Size childSize{minWidth, minHeight};
    if (Widget* child = firstChild()) {
        childSize = child->measure(Constraints{minWidth, maxWidth, minHeight, maxHeight});
    }
    const Size size{width_.isAuto() ? childSize.width : maxWidth,
                    height_.isAuto() ? childSize.height : maxHeight};
    return constraints.constrain(size);
}

void SizedBoxWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    if (Widget* child = firstChild()) {
        child->arrange(bounds);
    }
}

void SizedBoxWidget::paint(RenderContext& context)
{
    if (Widget* child = firstChild()) {
        child->paint(context);
    }
}

ContainerWidget::ContainerWidget(WidgetSlot child,
                                EdgeInsets padding,
                                BoxStyle box,
                                Dimension width,
                                Dimension height)
    : padding_(padding), box_(box), width_(width), height_(height)
{
    addChild(child.take());
}

void ContainerWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<ContainerWidget&>(incoming);
    padding_ = next.padding_;
    box_ = next.box_;
    width_ = next.width_;
    height_ = next.height_;
}

Size ContainerWidget::measure(const Constraints& constraints)
{
    float minWidth = constraints.minWidth;
    float maxWidth = constraints.maxWidth;
    float minHeight = constraints.minHeight;
    float maxHeight = constraints.maxHeight;

    if (!width_.isAuto()) {
        minWidth = maxWidth = width_.resolveOr(constraints.maxWidth, 0.0f);
    }
    if (!height_.isAuto()) {
        minHeight = maxHeight = height_.resolveOr(constraints.maxHeight, 0.0f);
    }

    Size childSize = Size::zero();
    if (Widget* child = firstChild()) {
        childSize = child->measure(padding_.deflate(Constraints{minWidth, maxWidth, minHeight, maxHeight}));
    }
    const Size size{width_.isAuto() ? childSize.width + padding_.horizontal() : maxWidth,
                    height_.isAuto() ? childSize.height + padding_.vertical() : maxHeight};
    return constraints.constrain(size);
}

void ContainerWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    if (Widget* child = firstChild()) {
        child->arrange(padding_.deflate(bounds));
    }
}

void ContainerWidget::paint(RenderContext& context)
{
    if (box_.hasBackground() || box_.hasBorder()) {
        context.renderer().drawRect(bounds(), box_);
    }
    if (Widget* child = firstChild()) {
        child->paint(context);
    }
}

} // namespace auralis
