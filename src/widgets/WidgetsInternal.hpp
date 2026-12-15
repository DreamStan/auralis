#pragma once

#include <functional>
#include <string>
#include <vector>

#include "auralis/layout/FlexStyle.hpp"
#include "auralis/layout/LayoutNode.hpp"
#include "auralis/reactive/Binding.hpp"
#include "auralis/reactive/Subscription.hpp"
#include "auralis/core/Widget.hpp"
#include "auralis/styling/TextStyle.hpp"

namespace auralis {

class TextWidget final : public Widget {
public:
    TextWidget(std::string text, TextStyle style);
    TextWidget(std::function<std::string()> textProvider, TextStyle style);
    /** Bound text: the subscription keeps the cached string current and asks for a repaint. */
    TextWidget(Binding<std::string> binding, TextStyle style);

    /** Paints with `theme.text`; false once the builder set an explicit color. */
    bool themeColor = true;

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

private:
    std::string resolvedText() const;
    /** (Re)subscribes `binding_`, dropping the previous subscription. */
    void subscribeBinding();

    std::string text_;
    std::function<std::string()> textProvider_;
    Binding<std::string> binding_;
    Subscription bindingSubscription_;
    std::string boundText_;
    TextStyle style_;
};

class ButtonWidget final : public Widget {
public:
    explicit ButtonWidget(std::string label);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    std::function<void()> onClick;
    std::function<void(bool)> onHover;
    bool enabled = true;
    /** Interpolation state of the hover/pressed transition, kept across reconciles. */
    float hoverProgress = 0.0f;
    float pressProgress = 0.0f;

    static constexpr float kPaddingX = 12.0f;
    static constexpr float kPaddingY = 6.0f;

private:
    std::string label_;
    bool lastHovered_ = false;
};

/**
 * Shared Row/Column implementation.
 * Kept deliberately thin: all flexbox math lives in `auralis_layout`
 * (`FlexLayout` / `LayoutEngine`), this class only projects widget children into
 * `LayoutNode`s and hands the resulting frames back to them.
 */
class FlexWidget : public Widget {
public:
    explicit FlexWidget(FlexDirection direction);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

    FlexContainerStyle& containerStyle() { return containerStyle_; }

private:
    /** One layout node per child; the child itself stays the measurement leaf. */
    void syncNodes();
    /** Root node of this container; children point into `childNodes_`. */
    LayoutNode rootNode();

    FlexContainerStyle containerStyle_;
    std::vector<LayoutNode> childNodes_;
};

class RowWidget final : public FlexWidget {
public:
    RowWidget();
};

class ColumnWidget final : public FlexWidget {
public:
    ColumnWidget();
};

class ExpandedWidget final : public Widget {
public:
    ExpandedWidget(WidgetSlot child, float flex);

    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;
};

class PaddingWidget final : public Widget {
public:
    PaddingWidget(WidgetSlot child, EdgeInsets padding);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

private:
    EdgeInsets padding_;
};

class CenterWidget final : public Widget {
public:
    explicit CenterWidget(WidgetSlot child);

    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

private:
    Size childSize_{};
};

class SizedBoxWidget final : public Widget {
public:
    SizedBoxWidget(Dimension width, Dimension height, WidgetSlot child);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

private:
    Dimension width_;
    Dimension height_;
};

class ContainerWidget final : public Widget {
public:
    ContainerWidget(WidgetSlot child, EdgeInsets padding, BoxStyle box, Dimension width, Dimension height);

    void updateProps(Widget& incoming) override;
    Size measure(const Constraints& constraints) override;
    void arrange(const Rect& bounds) override;
    void paint(RenderContext& context) override;

private:
    EdgeInsets padding_;
    BoxStyle box_;
    Dimension width_;
    Dimension height_;
};

} // namespace auralis
