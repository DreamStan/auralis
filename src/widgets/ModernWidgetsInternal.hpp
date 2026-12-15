#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "auralis/core/Widget.hpp"
#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/reactive/Binding.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/reactive/ReactiveScheduler.hpp"
#include "auralis/reactive/Subscription.hpp"
#include "auralis/styling/BoxStyle.hpp"
#include "auralis/styling/TextStyle.hpp"
#include "auralis/styling/Theme.hpp"

/**
 * Phase 5 components: internal widget classes plus the small helpers they share.
 * Nothing here is public API — the builders in `include/auralis/widgets` are.
 */
namespace auralis {

namespace detail {

/** The widget's content changed: ask for measure/arrange on the next frame. */
inline void requestRelayout()
{
    ReactiveScheduler::shared().markDirty();
}

/** Applies the builder's explicit key, if it has one. */
inline WidgetPtr applyKey(WidgetPtr widget, const WidgetKey& key)
{
    widget->setKey(key);
    return widget;
}

/** Byte index of the code point boundary before `index` (UTF-8 safe). */
inline std::size_t previousCodePoint(const std::string& text, std::size_t index)
{
    if (index == 0 || index > text.size()) {
        return 0;
    }
    std::size_t position = index - 1;
    while (position > 0 && (static_cast<unsigned char>(text[position]) & 0xC0u) == 0x80u) {
        --position;
    }
    return position;
}

/** Byte index of the code point boundary after `index` (UTF-8 safe). */
inline std::size_t nextCodePoint(const std::string& text, std::size_t index)
{
    if (index >= text.size()) {
        return text.size();
    }
    std::size_t position = index + 1;
    while (position < text.size() && (static_cast<unsigned char>(text[position]) & 0xC0u) == 0x80u) {
        ++position;
    }
    return position;
}

/** Open/closed state of an overlay: plain value, writable property or read only binding. */
struct OverlayState {
    std::optional<Property<bool>> property;
    std::optional<Binding<bool>> binding;
    bool direct = false;
    /** Last value the builder supplied, so a local dismissal is not undone. */
    bool declarative = false;

    /** Takes over the declarative state of a rebuilt overlay. */
    void adopt(const OverlayState& next)
    {
        property = next.property;
        binding = next.binding;
        if (next.direct != declarative) {
            direct = next.direct;
        }
        declarative = next.direct;
    }

    bool isOpen() const
    {
        if (binding && binding->valid()) {
            return binding->get();
        }
        return property ? property->get() : direct;
    }

    /** Closes the overlay, writing the reactive source when there is one. */
    void close()
    {
        direct = false;
        if (property) {
            property->set(false);
        }
    }
};

/** Paints a small solid arrow with three stacked rectangles (no line primitive available). */
inline void drawDownArrow(Renderer& renderer, Point center, float width, Color color)
{
    BoxStyle box;
    box.background = color;
    const float rowHeight = 2.0f;
    float rowWidth = width;
    for (int row = 0; row < 3; ++row) {
        renderer.drawRect(Rect{center.x - rowWidth * 0.5f,
                               center.y - rowHeight * 1.5f + static_cast<float>(row) * rowHeight,
                               rowWidth,
                               rowHeight},
                          box);
        rowWidth -= width / 4.0f;
    }
}

/** Paints a check mark as a descending then an ascending staircase of squares. */
inline void drawCheckMark(Renderer& renderer, const Rect& box, Color color)
{
    const float unit = box.width / 6.0f;
    BoxStyle style;
    style.background = color;
    renderer.drawRect(Rect{box.x + unit, box.y + unit * 3.0f, unit, unit * 2.0f}, style);
    renderer.drawRect(Rect{box.x + unit * 2.0f, box.y + unit * 4.0f, unit, unit * 2.0f}, style);
    renderer.drawRect(Rect{box.x + unit * 3.0f, box.y + unit * 2.0f, unit * 2.0f, unit * 2.0f}, style);
    renderer.drawRect(Rect{box.x + unit * 4.0f, box.y + unit, unit * 2.0f, unit * 2.0f}, style);
}

} // namespace detail

// Stack

class PositionedWidget final : public Widget {
public:
    PositionedWidget(WidgetSlot child, float x, float y);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    float offsetX() const { return x_; }
    float offsetY() const { return y_; }

private:
    float x_;
    float y_;
};

class StackWidget final : public Widget {
public:
    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

private:
    std::vector<Size> childSizes_;
};

// Card

class CardWidget final : public Widget {
public:
    CardWidget(WidgetSlot child, EdgeInsets padding);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    void setBackground(std::optional<Color> color) { background_ = color; }
    void setBorderRadius(std::optional<float> radius) { borderRadius_ = radius; }
    void setBorder(float width, std::optional<Color> color)
    {
        borderWidth_ = width;
        borderColor_ = color;
    }

private:
    EdgeInsets padding_;
    std::optional<Color> background_;
    std::optional<float> borderRadius_;
    float borderWidth_ = -1.0f;
    std::optional<Color> borderColor_;
};

// Scaffold / AppBar

class AppBarWidget final : public Widget {
public:
    AppBarWidget(std::string title, float height);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    float barHeight() const { return height_; }

    static constexpr float kPaddingX = 16.0f;
    static constexpr float kActionGap = 8.0f;

private:
    std::string title_;
    float height_;
    std::vector<Size> actionSizes_;
};

class ScaffoldWidget final : public Widget {
public:
    ScaffoldWidget(WidgetSlot appBar, WidgetSlot body);

    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

private:
    Widget* appBar(Widget*& body) const;
    float barHeight_;
};

// TextField

class TextFieldWidget final : public Widget {
public:
    explicit TextFieldWidget(std::string text);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    std::optional<Property<std::string>> property;
    std::string placeholder;
    std::function<void(const std::string&)> onChange;
    std::function<void(const std::string&)> onSubmit;
    bool enabled = true;

    static constexpr float kPaddingX = 10.0f;
    static constexpr float kPaddingY = 8.0f;
    static constexpr float kMinWidth = 120.0f;

    /** (Re)subscribes `property`; called by the builder and on every props update. */
    void resubscribe();

private:
    void commit();
    void handleKeyboard(InputContext& input);
    void insertText(const std::string& text);
    TextStyle style() const;

    std::string text_;
    /** The text the builder last supplied: local edits win over a stale rebuild. */
    std::string declarativeText_;
    std::size_t cursor_ = 0;
    Subscription subscription_;
};

// Checkbox / RadioButton

class CheckboxWidget final : public Widget {
public:
    explicit CheckboxWidget(std::string label);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    std::optional<Property<bool>> property;
    std::function<void(bool)> onChange;
    bool checked = false;
    /** Last value the builder supplied; a click stays until the caller changes it. */
    bool declarativeChecked = false;
    bool enabled = true;

    static constexpr float kBoxSize = 18.0f;
    static constexpr float kGap = 8.0f;

    void resubscribe();

private:
    void setChecked(bool value);

    std::string label_;
    Subscription subscription_;
};

class RadioButtonWidget final : public Widget {
public:
    explicit RadioButtonWidget(std::string label);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    std::function<bool()> selectedProvider;
    std::function<void()> selectAction;
    std::function<void()> onSelect;
    bool selected = false;
    bool declarativeSelected = false;
    bool enabled = true;

    static constexpr float kDotSize = 18.0f;
    static constexpr float kGap = 8.0f;

private:
    bool isSelected() const { return selectedProvider ? selectedProvider() : selected; }

    std::string label_;
};

// Slider

class SliderWidget final : public Widget {
public:
    SliderWidget(float min, float max);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    std::optional<Property<float>> property;
    std::function<void(float)> onChange;
    float value = 0.0f;
    /** Last value the builder supplied; a drag stays until the caller changes it. */
    float declarativeValue = 0.0f;
    bool enabled = true;

    static constexpr float kHeight = 22.0f;
    static constexpr float kTrackHeight = 4.0f;
    static constexpr float kKnobRadius = 7.0f;

    void resubscribe();
    float clampValue(float next) const;

private:
    void setValue(float next);
    void setValueFromPointer(float x);
    Rect trackRect() const;
    float normalized() const;

    float min_;
    float max_;
    bool dragging_ = false;
    Subscription subscription_;
};

// ComboBox

class ComboBoxWidget final : public Widget {
public:
    explicit ComboBoxWidget(std::vector<std::string> items);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    std::optional<Property<int>> property;
    std::function<void(int)> onChange;
    int selectedIndex = -1;
    /** Last index the builder supplied; a pick stays until the caller changes it. */
    int declarativeIndex = -1;
    bool enabled = true;
    bool expanded = false;

    static constexpr float kItemHeight = 26.0f;
    static constexpr float kPaddingX = 10.0f;

    void resubscribe();

private:
    void select(int index);
    void setExpanded(bool value);
    Rect listRect() const;
    std::string selectedText() const;

    std::vector<std::string> items_;
    Subscription subscription_;
};

// ScrollView / ListView

class ScrollViewWidget final : public Widget {
public:
    ScrollViewWidget(WidgetSlot child, float scrollSpeed);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    static constexpr float kScrollbarWidth = 4.0f;

private:
    float maxScroll() const { return std::max(0.0f, contentHeight_ - viewportHeight_); }
    void arrangeContent();
    void paintScrollbar(RenderContext& context) const;

    float scrollSpeed_;
    float scrollOffset_ = 0.0f;
    float contentHeight_ = 0.0f;
    float viewportHeight_ = 0.0f;
};

class ListViewWidget final : public Widget {
public:
    ListViewWidget(std::size_t itemCount,
                   float itemHeight,
                   std::function<WidgetPtr(std::size_t)> itemBuilder,
                   float scrollSpeed);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    static constexpr float kScrollbarWidth = 4.0f;
    /** Rows shown when nothing bounds the viewport (a list needs a height to virtualize). */
    static constexpr float kUnboundedViewportRows = 8.0f;

private:
    float contentHeight() const { return static_cast<float>(itemCount_) * itemHeight_; }
    float maxScroll() const { return std::max(0.0f, contentHeight() - viewportHeight_); }
    /** Rebuilds the visible window when it moved, then measures and places its rows. */
    void syncWindow(float width);
    void arrangeRows(float width);
    void paintScrollbar(RenderContext& context) const;

    std::size_t itemCount_;
    float itemHeight_;
    std::function<WidgetPtr(std::size_t)> itemBuilder_;
    float scrollSpeed_;
    float scrollOffset_ = 0.0f;
    float viewportHeight_ = 0.0f;
    std::size_t windowFirst_ = 0;
    std::size_t windowLast_ = 0;
    bool windowValid_ = false;
    std::vector<std::size_t> rowIndices_;
};

// ThemeProvider

class ThemeProviderWidget final : public Widget {
public:
    ThemeProviderWidget(WidgetSlot child, Theme theme);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    std::optional<Property<Theme>> property;
    std::optional<Binding<Theme>> binding;

    void resubscribe();

private:
    /** Static theme, live property or live binding — whatever is set. */
    Theme resolved() const;

    Theme theme_;
    Subscription subscription_;
};

// Dialog / Popup

class DialogWidget final : public Widget {
public:
    DialogWidget(WidgetSlot card, float width);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    detail::OverlayState openState;
    std::function<void()> onDismiss;
    float preferredWidth = 360.0f;

    static constexpr float kBackdropAlpha = 0.42f;

    void resubscribe();

private:
    void dismiss();
    Rect cardRect() const;

    Size cardSize_{};
    Subscription subscription_;
};

class PopupWidget final : public Widget {
public:
    explicit PopupWidget(WidgetSlot child);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    detail::OverlayState openState;
    std::function<void()> onDismiss;
    float offsetX = 0.0f;
    float offsetY = 0.0f;

    void resubscribe();

private:
    void dismiss();

    Size childSize_{};
    Subscription subscription_;
};

} // namespace auralis
