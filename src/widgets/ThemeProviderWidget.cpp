#include <utility>

#include "auralis/styling/ThemeProvider.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

ThemeProviderWidget::ThemeProviderWidget(WidgetSlot child, Theme theme) : theme_(theme)
{
    addChild(child.take());
}

void ThemeProviderWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<ThemeProviderWidget&>(incoming);
    theme_ = next.theme_;
    property = std::move(next.property);
    binding = std::move(next.binding);
    resubscribe();
}

void ThemeProviderWidget::resubscribe()
{
    subscription_.cancel();
    if (!binding || !binding->valid()) {
        return;
    }
    subscription_ = binding->subscribe([](const Theme&) { detail::requestRelayout(); });
}

Theme ThemeProviderWidget::resolved() const
{
    if (property) {
        return property->get();
    }
    if (binding && binding->valid()) {
        return binding->get();
    }
    return theme_;
}

Size ThemeProviderWidget::measure(const Constraints& constraints)
{
    if (Widget* child = firstChild()) {
        return child->measure(constraints);
    }
    return constraints.constrain(Size::zero());
}

void ThemeProviderWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    if (Widget* child = firstChild()) {
        child->arrange(bounds);
    }
}

void ThemeProviderWidget::paint(RenderContext& context)
{
    Widget* child = firstChild();
    if (!child) {
        return;
    }
    // The subtree below paints with the scoped theme; the rest of the tree keeps
    // the application theme because `context` is only shadowed here.
    Theme scoped = resolved();
    RenderContext scopedContext = context.withTheme(scoped);
    child->paint(scopedContext);
}

// Builder

ThemeProvider::ThemeProvider(Theme theme, WidgetSlot child)
    : theme_(theme), child_(child.take())
{
}

ThemeProvider::ThemeProvider(Property<Theme>& theme, WidgetSlot child)
    : theme_(theme.get()), child_(child.take())
{
    property_ = theme;
}

ThemeProvider::ThemeProvider(Binding<Theme> theme, WidgetSlot child)
    : theme_(theme.get()), binding_(std::move(theme)), child_(child.take())
{
}

ThemeProvider& ThemeProvider::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr ThemeProvider::build()
{
    auto widget = std::make_unique<ThemeProviderWidget>(std::move(child_), theme_);
    widget->property = std::move(property_);
    widget->binding = std::move(binding_);
    widget->resubscribe();
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
