#include <utility>

#include "auralis/widgets/Button.hpp"
#include "auralis/widgets/Center.hpp"
#include "auralis/widgets/Column.hpp"
#include "auralis/widgets/Container.hpp"
#include "auralis/widgets/Expanded.hpp"
#include "auralis/widgets/Padding.hpp"
#include "auralis/widgets/Row.hpp"
#include "auralis/widgets/SizedBox.hpp"
#include "auralis/widgets/Text.hpp"

#include "widgets/WidgetsInternal.hpp"

namespace auralis {

namespace {

WidgetPtr withKey(WidgetPtr widget, const WidgetKey& key)
{
    widget->setKey(key);
    return widget;
}

FlexWidget& appendChildren(FlexWidget& container, std::vector<WidgetSlot>& children)
{
    for (WidgetSlot& slot : children) {
        container.addChild(slot.take());
    }
    return container;
}

} // namespace

// Text

Text::Text(std::string text) : text_(std::move(text)) {}

Text::Text(std::function<std::string()> textProvider) : textProvider_(std::move(textProvider)) {}

Text::Text(Binding<std::string> binding) : binding_(std::move(binding)) {}

Text& Text::fontSize(float size)
{
    style_.fontSize = size;
    return *this;
}

Text& Text::bold()
{
    style_.fontWeight = FontWeight::Bold;
    return *this;
}

Text& Text::weight(FontWeight fontWeight)
{
    style_.fontWeight = fontWeight;
    return *this;
}

Text& Text::color(Color color)
{
    style_.color = color;
    themeColor_ = false;
    return *this;
}

Text& Text::align(TextAlign textAlign)
{
    style_.align = textAlign;
    return *this;
}

Text& Text::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Text::build()
{
    auto widget = std::make_unique<TextWidget>(std::move(text_), style_);
    if (textProvider_) {
        widget = std::make_unique<TextWidget>(std::move(textProvider_), style_);
    }
    else if (binding_.valid()) {
        widget = std::make_unique<TextWidget>(binding_, style_);
    }
    widget->themeColor = themeColor_;
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

// Button

Button::Button(std::string label) : label_(std::move(label)) {}

Button& Button::onClick(std::function<void()> callback)
{
    onClick_ = std::move(callback);
    return *this;
}

Button& Button::onHover(std::function<void(bool)> callback)
{
    onHover_ = std::move(callback);
    return *this;
}

Button& Button::enabled(bool isEnabled)
{
    enabled_ = isEnabled;
    return *this;
}

Button& Button::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Button::build()
{
    auto widget = std::make_unique<ButtonWidget>(std::move(label_));
    widget->onClick = std::move(onClick_);
    widget->onHover = std::move(onHover_);
    widget->enabled = enabled_;
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

// Row

Row::Row(std::initializer_list<WidgetSlot> children) : Row(std::vector<WidgetSlot>(children)) {}

Row::Row(std::vector<WidgetSlot> children) : children_(std::move(children))
{
    style_.direction = FlexDirection::Row;
}

Row& Row::spacing(float gap)
{
    style_.gap = gap;
    return *this;
}

Row& Row::padding(const EdgeInsets& padding)
{
    style_.padding = padding;
    return *this;
}

Row& Row::padding(float all)
{
    style_.padding = EdgeInsets::all(all);
    return *this;
}

Row& Row::align(AlignItems alignItems)
{
    style_.alignItems = alignItems;
    return *this;
}

Row& Row::justify(JustifyContent justifyContent)
{
    style_.justifyContent = justifyContent;
    return *this;
}

Row& Row::wrap(FlexWrap flexWrap)
{
    style_.wrap = flexWrap;
    return *this;
}

Row& Row::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Row::build()
{
    auto widget = std::make_unique<RowWidget>();
    widget->containerStyle() = style_;
    appendChildren(*widget, children_);
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

// Column

Column::Column(std::initializer_list<WidgetSlot> children) : Column(std::vector<WidgetSlot>(children))
{
}

Column::Column(std::vector<WidgetSlot> children) : children_(std::move(children))
{
    style_.direction = FlexDirection::Column;
}

Column& Column::spacing(float gap)
{
    style_.gap = gap;
    return *this;
}

Column& Column::padding(const EdgeInsets& padding)
{
    style_.padding = padding;
    return *this;
}

Column& Column::padding(float all)
{
    style_.padding = EdgeInsets::all(all);
    return *this;
}

Column& Column::align(AlignItems alignItems)
{
    style_.alignItems = alignItems;
    return *this;
}

Column& Column::justify(JustifyContent justifyContent)
{
    style_.justifyContent = justifyContent;
    return *this;
}

Column& Column::wrap(FlexWrap flexWrap)
{
    style_.wrap = flexWrap;
    return *this;
}

Column& Column::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Column::build()
{
    auto widget = std::make_unique<ColumnWidget>();
    widget->containerStyle() = style_;
    appendChildren(*widget, children_);
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

// Expanded / Spacer

Expanded::Expanded(WidgetSlot child, float flex) : child_(child.take()), flex_(flex) {}

Expanded& Expanded::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Expanded::build()
{
    auto widget = std::make_unique<ExpandedWidget>(std::move(child_), flex_);
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

Spacer::Spacer(float flex) : flex_(flex) {}

Spacer& Spacer::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Spacer::build()
{
    auto widget = std::make_unique<ExpandedWidget>(WidgetSlot{}, flex_);
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

// Padding

Padding::Padding(WidgetSlot child, const EdgeInsets& padding)
    : child_(child.take()), padding_(padding)
{
}

Padding::Padding(WidgetSlot child, float padding)
    : child_(child.take()), padding_(EdgeInsets::all(padding))
{
}

Padding& Padding::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Padding::build()
{
    auto widget = std::make_unique<PaddingWidget>(std::move(child_), padding_);
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

// Center

Center::Center(WidgetSlot child) : child_(child.take()) {}

Center& Center::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Center::build()
{
    auto widget = std::make_unique<CenterWidget>(std::move(child_));
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

// SizedBox

SizedBox::SizedBox(Dimension width, Dimension height, WidgetSlot child)
    : width_(width), height_(height), child_(child.take())
{
}

SizedBox& SizedBox::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr SizedBox::build()
{
    auto widget = std::make_unique<SizedBoxWidget>(width_, height_, std::move(child_));
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

// Container

Container::Container(WidgetSlot child) : child_(child.take()) {}

Container& Container::padding(const EdgeInsets& padding)
{
    padding_ = padding;
    return *this;
}

Container& Container::padding(float all)
{
    padding_ = EdgeInsets::all(all);
    return *this;
}

Container& Container::background(Color color)
{
    box_.background = color;
    return *this;
}

Container& Container::borderRadius(float radius)
{
    box_.borderRadius = radius;
    return *this;
}

Container& Container::border(float width, Color color)
{
    box_.borderWidth = width;
    box_.borderColor = color;
    return *this;
}

Container& Container::width(Dimension width)
{
    width_ = width;
    return *this;
}

Container& Container::height(Dimension height)
{
    height_ = height;
    return *this;
}

Container& Container::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Container::build()
{
    auto widget = std::make_unique<ContainerWidget>(std::move(child_), padding_, box_, width_, height_);
    applyFlex(*widget);
    return withKey(std::move(widget), key_);
}

} // namespace auralis
