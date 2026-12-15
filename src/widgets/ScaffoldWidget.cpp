#include <algorithm>
#include <utility>

#include "auralis/rendering/TextMetrics.hpp"
#include "auralis/widgets/Scaffold.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

AppBarWidget::AppBarWidget(std::string title, float height)
    : title_(std::move(title)), height_(height)
{
}

void AppBarWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<AppBarWidget&>(incoming);
    title_ = std::move(next.title_);
    height_ = next.height_;
}

Size AppBarWidget::measure(const Constraints& constraints)
{
    actionSizes_.clear();
    float actionsWidth = 0.0f;
    for (Widget* action : children()) {
        const Size size = action->measure(Constraints{0.0f, constraints.maxWidth, 0.0f, height_});
        actionSizes_.push_back(size);
        actionsWidth += size.width;
    }
    if (!children().empty()) {
        actionsWidth += kActionGap * static_cast<float>(children().size() - 1) + kPaddingX;
    }

    const Size titleSize = TextMetrics::measure(title_, TextStyle{18.0f, FontWeight::Bold});
    const float contentWidth = titleSize.width + kPaddingX * 2.0f + actionsWidth;
    const float width = constraints.isBoundedWidth() ? constraints.maxWidth : contentWidth;
    return constraints.constrain(Size{width, height_});
}

void AppBarWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    const auto& actions = children();
    float x = bounds.right() - kPaddingX;
    for (std::size_t index = actions.size(); index > 0; --index) {
        const Size size = actionSizes_[index - 1];
        x -= size.width;
        actions[index - 1]->arrange(
            Rect{x, bounds.y + (bounds.height - size.height) * 0.5f, size.width, size.height});
        x -= kActionGap;
    }
}

void AppBarWidget::paint(RenderContext& context)
{
    const Theme& theme = context.theme();

    BoxStyle box;
    box.background = theme.secondary;
    context.renderer().drawRect(bounds(), box);

    TextStyle style;
    style.fontSize = 18.0f;
    style.fontWeight = FontWeight::Bold;
    style.color = theme.onPrimary;
    const Rect titleRect = bounds().inset(0.0f, kPaddingX, 0.0f, kPaddingX);
    context.renderer().drawText(titleRect, title_, style);

    for (Widget* action : children()) {
        action->paint(context);
    }
}

ScaffoldWidget::ScaffoldWidget(WidgetSlot appBarSlot, WidgetSlot bodySlot)
{
    if (appBarSlot) {
        addChild(appBarSlot.take());
    }
    if (bodySlot) {
        addChild(bodySlot.take());
    }
}

Widget* ScaffoldWidget::appBar(Widget*& body) const
{
    Widget* bar = nullptr;
    body = nullptr;
    for (Widget* child : children()) {
        if (dynamic_cast<AppBarWidget*>(child) != nullptr) {
            bar = child;
        }
        else {
            body = child;
        }
    }
    return bar;
}

Size ScaffoldWidget::measure(const Constraints& constraints)
{
    Widget* body = nullptr;
    Widget* bar = appBar(body);

    barHeight_ = 0.0f;
    if (bar) {
        barHeight_ = static_cast<AppBarWidget*>(bar)->barHeight();
        bar->measure(Constraints{constraints.minWidth, constraints.maxWidth, barHeight_, barHeight_});
    }

    const float maxBodyHeight =
        constraints.isBoundedHeight() ? std::max(0.0f, constraints.maxHeight - barHeight_) : kInfinity;
    Size bodySize = Size::zero();
    if (body) {
        bodySize = body->measure(Constraints{0.0f, constraints.maxWidth, 0.0f, maxBodyHeight});
    }

    const float width = constraints.isBoundedWidth() ? constraints.maxWidth
                                                     : std::max(bodySize.width, constraints.minWidth);
    const float height = constraints.isBoundedHeight() ? constraints.maxHeight : barHeight_ + bodySize.height;
    return constraints.constrain(Size{width, height});
}

void ScaffoldWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    Widget* body = nullptr;
    Widget* bar = appBar(body);

    const float barHeight = bar ? static_cast<AppBarWidget*>(bar)->barHeight() : 0.0f;
    if (bar) {
        bar->arrange(Rect{bounds.x, bounds.y, bounds.width, barHeight});
    }
    if (body) {
        // The body takes every pixel the app bar left over.
        body->arrange(
            Rect{bounds.x, bounds.y + barHeight, bounds.width, std::max(0.0f, bounds.height - barHeight)});
    }
}

void ScaffoldWidget::paint(RenderContext& context)
{
    for (Widget* child : children()) {
        child->paint(context);
    }
}

// Builders

AppBar::AppBar(std::string title) : title_(std::move(title)) {}

AppBar& AppBar::actions(std::initializer_list<WidgetSlot> actions)
{
    actions_.assign(actions.begin(), actions.end());
    return *this;
}

AppBar& AppBar::actions(std::vector<WidgetSlot> actions)
{
    actions_ = std::move(actions);
    return *this;
}

AppBar& AppBar::height(float value)
{
    height_ = value;
    return *this;
}

AppBar& AppBar::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr AppBar::build()
{
    auto widget = std::make_unique<AppBarWidget>(std::move(title_), height_);
    for (WidgetSlot& action : actions_) {
        widget->addChild(action.take());
    }
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

Scaffold::Scaffold() = default;

Scaffold& Scaffold::appBar(WidgetSlot appBarSlot)
{
    appBar_ = std::move(appBarSlot);
    return *this;
}

Scaffold& Scaffold::body(WidgetSlot bodySlot)
{
    body_ = std::move(bodySlot);
    return *this;
}

Scaffold& Scaffold::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr Scaffold::build()
{
    auto widget = std::make_unique<ScaffoldWidget>(std::move(appBar_), std::move(body_));
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
