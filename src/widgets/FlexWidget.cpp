#include "widgets/WidgetsInternal.hpp"

#include "auralis/layout/LayoutEngine.hpp"

namespace auralis {

FlexWidget::FlexWidget(FlexDirection direction)
{
    containerStyle_.direction = direction;
}

void FlexWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<FlexWidget&>(incoming);
    containerStyle_ = next.containerStyle_;
}

void FlexWidget::syncNodes()
{
    const auto& kids = children();
    childNodes_.resize(kids.size());
    for (std::size_t index = 0; index < kids.size(); ++index) {
        Widget* child = kids[index];
        LayoutNode& node = childNodes_[index];
        node = LayoutNode{};
        node.flex = child->flexStyle();
        node.measureContent = [child](const Constraints& constraints) {
            return child->measure(constraints);
        };
    }
}

LayoutNode FlexWidget::rootNode()
{
    LayoutNode root;
    root.container = containerStyle_;
    root.children.reserve(childNodes_.size());
    for (LayoutNode& child : childNodes_) {
        root.children.push_back(&child);
    }
    return root;
}

Size FlexWidget::measure(const Constraints& constraints)
{
    syncNodes();
    // Measure + arrange on the scratch layout tree: the widgets' own bounds are
    // untouched, only `LayoutNode::frame` is written.
    LayoutNode root = rootNode();
    return LayoutEngine::layout(root, constraints);
}

void FlexWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    syncNodes();
    LayoutNode root = rootNode();
    LayoutEngine::arrange(root, bounds);

    const auto& kids = children();
    for (std::size_t index = 0; index < kids.size(); ++index) {
        // The engine places leaf nodes; the widget arranges itself (and its own
        // subtree) inside the frame it was given.
        kids[index]->arrange(childNodes_[index].frame);
    }
}

void FlexWidget::paint(RenderContext& context)
{
    for (Widget* child : children()) {
        child->paint(context);
    }
}

RowWidget::RowWidget() : FlexWidget(FlexDirection::Row) {}

ColumnWidget::ColumnWidget() : FlexWidget(FlexDirection::Column) {}

} // namespace auralis
