#include "auralis/reactive/ReactiveScheduler.hpp"
#include "auralis/rendering/TextMetrics.hpp"
#include "widgets/WidgetsInternal.hpp"

namespace auralis {

TextWidget::TextWidget(std::string text, TextStyle style) : text_(std::move(text)), style_(style) {}

TextWidget::TextWidget(std::function<std::string()> textProvider, TextStyle style)
    : textProvider_(std::move(textProvider)), style_(style)
{
}

TextWidget::TextWidget(Binding<std::string> binding, TextStyle style)
    : binding_(std::move(binding)), style_(style)
{
    subscribeBinding();
}

void TextWidget::subscribeBinding()
{
    bindingSubscription_.cancel();
    if (!binding_.valid()) {
        boundText_.clear();
        return;
    }
    boundText_ = binding_.get();
    // The subscription lives exactly as long as the widget, so a destroyed widget
    // can never be called back. Changes only request a repaint: the text itself is
    // read from the cache while painting.
    bindingSubscription_ = binding_.subscribe([this](const std::string& value) {
        boundText_ = value;
        ReactiveScheduler::shared().markDirty();
    });
}

void TextWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<TextWidget&>(incoming);
    text_ = std::move(next.text_);
    textProvider_ = std::move(next.textProvider_);
    style_ = next.style_;
    themeColor = next.themeColor;
    binding_ = std::move(next.binding_);
    // Content came from the incoming widget: re-point the subscription.
    subscribeBinding();
}

std::string TextWidget::resolvedText() const
{
    if (binding_.valid()) {
        return boundText_;
    }
    return textProvider_ ? textProvider_() : text_;
}

Size TextWidget::measure(const Constraints& constraints)
{
    return constraints.constrain(TextMetrics::measure(resolvedText(), style_));
}

void TextWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
}

void TextWidget::paint(RenderContext& context)
{
    TextStyle style = style_;
    if (themeColor) {
        // No explicit color: follow the theme, so a dark theme is actually readable.
        style.color = context.theme().text;
    }
    context.renderer().drawText(bounds(), resolvedText(), style);
}

} // namespace auralis
