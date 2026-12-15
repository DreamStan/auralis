#include <algorithm>
#include <utility>

#include "auralis/rendering/TextMetrics.hpp"
#include "auralis/widgets/TextField.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

TextFieldWidget::TextFieldWidget(std::string text)
    : text_(text), declarativeText_(std::move(text)), cursor_(text_.size())
{
}

void TextFieldWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<TextFieldWidget&>(incoming);
    placeholder = std::move(next.placeholder);
    onChange = std::move(next.onChange);
    onSubmit = std::move(next.onSubmit);
    enabled = next.enabled;

    // A bound property is the source of truth. Without one the widget keeps what
    // the user typed: only a text the caller actually changed is adopted.
    property = std::move(next.property);
    if (property) {
        text_ = property->get();
    }
    else if (next.text_ != declarativeText_) {
        text_ = next.text_;
    }
    declarativeText_ = std::move(next.text_);
    // `cursor_` is runtime state and stays where the user left it.
    cursor_ = std::min(cursor_, text_.size());
    resubscribe();
}

void TextFieldWidget::resubscribe()
{
    subscription_.cancel();
    if (!property) {
        return;
    }
    subscription_ = property->subscribe([this](const std::string& value) {
        if (value == text_) {
            return;
        }
        text_ = value;
        cursor_ = std::min(cursor_, text_.size());
        detail::requestRelayout();
    });
}

void TextFieldWidget::commit()
{
    if (property) {
        property->set(text_);
    }
    if (onChange) {
        onChange(text_);
    }
    detail::requestRelayout();
}

void TextFieldWidget::insertText(const std::string& text)
{
    if (text.empty()) {
        return;
    }
    text_.insert(cursor_, text);
    cursor_ += text.size();
    commit();
}

void TextFieldWidget::handleKeyboard(InputContext& input)
{
    for (const KeyEvent& event : input.keyEvents()) {
        if (!event.pressed) {
            continue;
        }
        switch (event.key) {
        case static_cast<int>(Key::Backspace):
            if (cursor_ > 0) {
                const std::size_t from = detail::previousCodePoint(text_, cursor_);
                text_.erase(from, cursor_ - from);
                cursor_ = from;
                commit();
            }
            break;
        case static_cast<int>(Key::Delete):
            if (cursor_ < text_.size()) {
                text_.erase(cursor_, detail::nextCodePoint(text_, cursor_) - cursor_);
                commit();
            }
            break;
        case static_cast<int>(Key::Left):
            cursor_ = detail::previousCodePoint(text_, cursor_);
            break;
        case static_cast<int>(Key::Right):
            cursor_ = detail::nextCodePoint(text_, cursor_);
            break;
        case static_cast<int>(Key::Home):
            cursor_ = 0;
            break;
        case static_cast<int>(Key::End):
            cursor_ = text_.size();
            break;
        case static_cast<int>(Key::Enter):
            if (onSubmit) {
                onSubmit(text_);
            }
            break;
        default:
            break;
        }
    }

    if (!input.textInput().empty()) {
        insertText(input.textInput());
    }
}

TextStyle TextFieldWidget::style() const
{
    TextStyle textStyle;
    textStyle.fontSize = 14.0f;
    return textStyle;
}

Size TextFieldWidget::measure(const Constraints& constraints)
{
    const std::string shown = text_.empty() ? placeholder : text_;
    const Size textSize = TextMetrics::measure(shown, style());
    const Size size{std::max(kMinWidth, textSize.width + kPaddingX * 2.0f + 4.0f),
                    textSize.height + kPaddingY * 2.0f};
    return constraints.constrain(size);
}

void TextFieldWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
}

void TextFieldWidget::paint(RenderContext& context)
{
    InputContext& input = context.input();
    const Theme& theme = context.theme();
    const InputContext::InteractionId interactionId = id().value();
    const bool hovered = enabled && input.hitTest(bounds());

    if (input.pointerPressed()) {
        if (hovered) {
            if (!input.isFocused(interactionId)) {
                cursor_ = text_.size();
            }
            input.requestFocus(interactionId);
        }
        else if (input.focused() == interactionId) {
            input.clearFocus();
        }
    }

    const bool focused = enabled && input.isFocused(interactionId);
    if (focused) {
        handleKeyboard(input);
    }

    BoxStyle box;
    // The input well is the theme background, never a hard coded white: on a dark
    // theme the light text token needs a dark well.
    box.background = enabled ? theme.background : theme.surface;
    box.borderRadius = theme.borderRadius;
    box.borderWidth = focused ? 2.0f : 1.0f;
    box.borderColor = focused ? theme.primary : theme.border;
    context.renderer().drawRect(bounds(), box);

    TextStyle textStyle = style();
    const Rect content = bounds().inset(kPaddingY, kPaddingX, kPaddingY, kPaddingX);

    if (text_.empty() && !placeholder.empty()) {
        textStyle.color = theme.textSecondary;
        context.renderer().drawText(content, placeholder, textStyle);
    }
    else {
        textStyle.color = enabled ? theme.text : theme.textSecondary;
        context.renderer().drawText(content, text_, textStyle);
    }

    if (focused) {
        const float caretX =
            content.x + context.renderer().measureText(text_.substr(0, cursor_), textStyle).width;
        BoxStyle caret;
        caret.background = theme.text;
        context.renderer().drawRect(
            Rect{caretX, content.y + 1.0f, 1.5f, std::max(0.0f, content.height - 2.0f)}, caret);
    }
}

// Builder

TextField::TextField() = default;

TextField::TextField(std::string text) : text_(std::move(text)) {}

TextField& TextField::text(std::string value)
{
    text_ = std::move(value);
    return *this;
}

TextField& TextField::placeholder(std::string value)
{
    placeholder_ = std::move(value);
    return *this;
}

TextField& TextField::bind(Property<std::string>& property)
{
    property_ = property;
    text_ = property.get();
    return *this;
}

TextField& TextField::onChange(std::function<void(const std::string&)> callback)
{
    onChange_ = std::move(callback);
    return *this;
}

TextField& TextField::onSubmit(std::function<void(const std::string&)> callback)
{
    onSubmit_ = std::move(callback);
    return *this;
}

TextField& TextField::enabled(bool isEnabled)
{
    enabled_ = isEnabled;
    return *this;
}

TextField& TextField::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr TextField::build()
{
    auto widget = std::make_unique<TextFieldWidget>(std::move(text_));
    widget->placeholder = std::move(placeholder_);
    widget->property = std::move(property_);
    widget->onChange = std::move(onChange_);
    widget->onSubmit = std::move(onSubmit_);
    widget->enabled = enabled_;
    widget->resubscribe();
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
