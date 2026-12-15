#include "auralis/core/Widget.hpp"

namespace auralis {

Widget::Widget() : id_(WidgetId::generate()) {}

Widget::~Widget() = default;

void Widget::update(BuildContext& context)
{
    onUpdate();
    for (Widget* child : childViews_) {
        child->update(context);
    }
}

void Widget::updateProps(Widget& incoming)
{
    key_ = incoming.key_;
    flexStyle_ = incoming.flexStyle_;
}

void Widget::addChild(WidgetPtr child)
{
    if (!child) {
        return;
    }
    childViews_.push_back(child.get());
    children_.push_back(std::move(child));
}

std::vector<WidgetPtr> Widget::takeChildren()
{
    childViews_.clear();
    return std::move(children_);
}

void Widget::setChildren(std::vector<WidgetPtr> children)
{
    children_.clear();
    children_ = std::move(children);
    childViews_.clear();
    childViews_.reserve(children_.size());
    for (const WidgetPtr& child : children_) {
        childViews_.push_back(child.get());
    }
}

} // namespace auralis
