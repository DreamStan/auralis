#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

#include "auralis/core/BuildContext.hpp"
#include "auralis/core/Lifecycle.hpp"
#include "auralis/core/WidgetId.hpp"
#include "auralis/core/WidgetKey.hpp"
#include "auralis/layout/Constraints.hpp"
#include "auralis/layout/FlexStyle.hpp"
#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/rendering/RenderContext.hpp"

namespace auralis {

class Widget;
using WidgetPtr = std::unique_ptr<Widget>;

/**
 * Owns one child widget while staying copyable, so that
 * `Column({Text("A"), Button("B")})` works with `std::initializer_list`, whose
 * elements are handed out as const references. Copying a slot therefore moves
 * the pointer out of the (const) source; a slot is a single use handle.
 */
class WidgetSlot {
public:
    WidgetSlot() = default;
    WidgetSlot(WidgetPtr widget) : widget_(std::move(widget)) {}
    WidgetSlot(const WidgetSlot& other) : widget_(std::move(other.widget_)) {}
    WidgetSlot(WidgetSlot&&) noexcept = default;
    WidgetSlot& operator=(const WidgetSlot& other)
    {
        widget_ = std::move(other.widget_);
        return *this;
    }
    WidgetSlot& operator=(WidgetSlot&&) noexcept = default;
    ~WidgetSlot() = default;

    WidgetPtr take() { return std::move(widget_); }
    Widget* get() const { return widget_.get(); }
    explicit operator bool() const { return widget_ != nullptr; }

private:
    mutable WidgetPtr widget_;
};

/** Base class of every UI element: identity, layout, painting and lifecycle. */
class Widget : public Lifecycle {
public:
    Widget();
    ~Widget() override;

    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;

    WidgetId id() const { return id_; }

    const WidgetKey& key() const { return key_; }
    void setKey(WidgetKey key) { key_ = std::move(key); }

    FlexStyle& flexStyle() { return flexStyle_; }
    const FlexStyle& flexStyle() const { return flexStyle_; }
    void setFlexStyle(const FlexStyle& style) { flexStyle_ = style; }

    /** Chainable flex item configuration, for hand written widget trees. */
    Widget& flexStyle(const FlexStyle& style)
    {
        flexStyle_ = style;
        return *this;
    }
    Widget& margin(const EdgeInsets& value)
    {
        flexStyle_.margin = value;
        return *this;
    }
    Widget& margin(float all)
    {
        flexStyle_.margin = EdgeInsets::all(all);
        return *this;
    }
    Widget& flexGrow(float value)
    {
        flexStyle_.grow = value;
        return *this;
    }
    Widget& flexShrink(float value)
    {
        flexStyle_.shrink = value;
        return *this;
    }
    Widget& flexBasis(Dimension value)
    {
        flexStyle_.basis = value;
        return *this;
    }
    Widget& alignSelf(AlignSelf value)
    {
        flexStyle_.alignSelf = value;
        return *this;
    }

    const Rect& bounds() const { return bounds_; }

    /** Intrinsic sizing step: no painting, no side effects. */
    virtual Size measure(const Constraints& constraints) = 0;
    /** Places the widget and its children inside `bounds`. No painting. */
    virtual void arrange(const Rect& bounds) = 0;
    virtual void paint(RenderContext& context) = 0;
    /** State refresh; the default implementation forwards to the children. */
    virtual void update(BuildContext& context);

    /**
     * Copies the declarative configuration of a freshly built `incoming` widget
     * of the *same concrete type* onto this (reused) instance.
     *
     * Reconciliation calls this instead of building a new widget, so the
     * instance keeps its `WidgetId` and its runtime state (hover, pressed,
     * caches, animation progress). `incoming` is a throwaway shell and may be
     * stripped of its move-only members. Implementations call
     * `Widget::updateProps` first and then move their own properties.
     */
    virtual void updateProps(Widget& incoming);

    void addChild(WidgetPtr child);
    const std::vector<Widget*>& children() const { return childViews_; }

    /** Detaches every child; used by tree reconciliation. */
    std::vector<WidgetPtr> takeChildren();
    /** Installs a new child list (reconciliation order) and rebuilds the views. */
    void setChildren(std::vector<WidgetPtr> children);

protected:
    void setBounds(const Rect& bounds) { bounds_ = bounds; }
    /** Single child widget (wrapper widgets) or nullptr. */
    Widget* firstChild() const { return childViews_.empty() ? nullptr : childViews_.front(); }

private:
    WidgetId id_;
    WidgetKey key_;
    FlexStyle flexStyle_;
    Rect bounds_;
    std::vector<WidgetPtr> children_;
    std::vector<Widget*> childViews_;
};

} // namespace auralis
