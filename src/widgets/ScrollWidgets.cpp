#include <algorithm>
#include <cmath>
#include <utility>

#include "auralis/widgets/ListView.hpp"
#include "auralis/widgets/ScrollView.hpp"
#include "widgets/ModernWidgetsInternal.hpp"

namespace auralis {

ScrollViewWidget::ScrollViewWidget(WidgetSlot child, float scrollSpeed) : scrollSpeed_(scrollSpeed)
{
    addChild(child.take());
}

void ScrollViewWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    // `scrollOffset_` is runtime state and deliberately survives the update.
    scrollSpeed_ = static_cast<ScrollViewWidget&>(incoming).scrollSpeed_;
}

Size ScrollViewWidget::measure(const Constraints& constraints)
{
    Widget* child = firstChild();
    if (!child) {
        contentHeight_ = 0.0f;
        return constraints.constrain(Size::zero());
    }
    // The content may be taller than the viewport: measure it against an
    // unbounded height and only remember how tall it wants to be.
    const Size childSize = child->measure(Constraints{constraints.minWidth, constraints.maxWidth, 0.0f, kInfinity});
    contentHeight_ = childSize.height;

    const float height = constraints.isBoundedHeight() ? constraints.maxHeight : childSize.height;
    return constraints.constrain(Size{childSize.width, height});
}

void ScrollViewWidget::arrangeContent()
{
    if (Widget* child = firstChild()) {
        child->arrange(Rect{bounds().x, bounds().y - scrollOffset_, bounds().width, contentHeight_});
    }
}

void ScrollViewWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    viewportHeight_ = bounds.height;
    scrollOffset_ = std::clamp(scrollOffset_, 0.0f, maxScroll());
    arrangeContent();
}

void ScrollViewWidget::paint(RenderContext& context)
{
    InputContext& input = context.input();

    if (input.hitTest(bounds()) && input.scrollY() != 0.0f) {
        scrollOffset_ = std::clamp(scrollOffset_ - input.scrollY() * scrollSpeed_, 0.0f, maxScroll());
        // Scrolling moves the content but does not resize it: re-place it right
        // away so the paint below shows the new offset.
        arrangeContent();
    }

    context.pushClipRect(bounds());
    if (Widget* child = firstChild()) {
        child->paint(context);
    }
    context.popClipRect();

    paintScrollbar(context);
}

void ScrollViewWidget::paintScrollbar(RenderContext& context) const
{
    const float maxOffset = maxScroll();
    if (maxOffset <= 0.0f || viewportHeight_ <= 0.0f || bounds().width <= kScrollbarWidth + 2.0f) {
        return;
    }
    const Theme& theme = context.theme();
    const float trackHeight = bounds().height - 4.0f;
    const float thumbHeight = std::max(24.0f, trackHeight * (viewportHeight_ / contentHeight_));
    const float t = scrollOffset_ / maxOffset;
    const float thumbY = bounds().y + 2.0f + (trackHeight - thumbHeight) * t;

    BoxStyle thumb;
    thumb.background = theme.textSecondary.withAlpha(0.45f);
    thumb.borderRadius = kScrollbarWidth * 0.5f;
    context.renderer().drawRect(
        Rect{bounds().right() - kScrollbarWidth - 2.0f, thumbY, kScrollbarWidth, thumbHeight}, thumb);
}

// Builder

ScrollView::ScrollView(WidgetSlot child) : child_(child.take()) {}

ScrollView& ScrollView::scrollSpeed(float pixelsPerNotch)
{
    scrollSpeed_ = pixelsPerNotch;
    return *this;
}

ScrollView& ScrollView::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr ScrollView::build()
{
    auto widget = std::make_unique<ScrollViewWidget>(std::move(child_), scrollSpeed_);
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

ListViewWidget::ListViewWidget(std::size_t itemCount,
                               float itemHeight,
                               std::function<WidgetPtr(std::size_t)> itemBuilder,
                               float scrollSpeed)
    : itemCount_(itemCount), itemHeight_(itemHeight), itemBuilder_(std::move(itemBuilder)),
      scrollSpeed_(scrollSpeed)
{
}

void ListViewWidget::updateProps(Widget& incoming)
{
    Widget::updateProps(incoming);
    auto& next = static_cast<ListViewWidget&>(incoming);
    itemCount_ = next.itemCount_;
    itemHeight_ = next.itemHeight_;
    itemBuilder_ = std::move(next.itemBuilder_);
    scrollSpeed_ = next.scrollSpeed_;
    // `scrollOffset_` and the live row window are runtime state.
    if (rowIndices_.size() != children().size()) {
        // A reconcile replaced the rows: rebuild the window from scratch.
        rowIndices_.clear();
        windowValid_ = false;
    }
}

void ListViewWidget::syncWindow(float width)
{
    scrollOffset_ = std::clamp(scrollOffset_, 0.0f, maxScroll());

    std::size_t first = 0;
    std::size_t last = 0;
    if (itemHeight_ > 0.0f) {
        first = std::min(itemCount_,
                         static_cast<std::size_t>(std::floor(scrollOffset_ / itemHeight_)));
        const std::size_t visible =
            static_cast<std::size_t>(std::ceil(viewportHeight_ / itemHeight_)) + 1;
        last = std::min(itemCount_, first + visible);
    }
    else {
        last = itemCount_;
    }

    const bool windowMoved = !windowValid_ || first != windowFirst_ || last != windowLast_ ||
                             rowIndices_.size() != children().size();

    if (windowMoved) {
        // Keep the rows of the previous window that are still visible, build only
        // the ones that scrolled into view.
        std::vector<WidgetPtr> previous = takeChildren();
        std::vector<std::size_t> previousIndices = std::move(rowIndices_);
        rowIndices_.clear();

        std::vector<WidgetPtr> rows;
        rows.reserve(last - first);
        for (std::size_t index = first; index < last; ++index) {
            WidgetPtr row;
            for (std::size_t slot = 0; slot < previousIndices.size(); ++slot) {
                if (previousIndices[slot] == index && slot < previous.size() && previous[slot]) {
                    row = std::move(previous[slot]);
                    break;
                }
            }
            if (!row && itemBuilder_) {
                row = itemBuilder_(index);
            }
            if (!row) {
                continue;
            }
            rowIndices_.push_back(index);
            rows.push_back(std::move(row));
        }
        setChildren(std::move(rows));
        windowFirst_ = first;
        windowLast_ = last;
        windowValid_ = true;
    }

    const float rowWidth = std::max(0.0f, width);
    for (Widget* row : children()) {
        row->measure(Constraints{0.0f, rowWidth, itemHeight_, itemHeight_});
    }
}

void ListViewWidget::arrangeRows(float width)
{
    const auto& rows = children();
    for (std::size_t slot = 0; slot < rows.size(); ++slot) {
        const float y = bounds().y + static_cast<float>(rowIndices_[slot]) * itemHeight_ - scrollOffset_;
        rows[slot]->arrange(Rect{bounds().x, y, width, itemHeight_});
    }
}

Size ListViewWidget::measure(const Constraints& constraints)
{
    // A virtualized list needs a bounded viewport. Without one (inside an unbounded
    // column, for instance) it must not claim the full content height: that would
    // make every sibling shrink. Fall back to a small default window instead; the
    // rows outside it are virtualized away anyway.
    viewportHeight_ = constraints.isBoundedHeight()
                          ? constraints.maxHeight
                          : std::min(contentHeight(), itemHeight_ * kUnboundedViewportRows);
    const float width = constraints.isBoundedWidth() ? constraints.maxWidth : 0.0f;
    syncWindow(width);
    return constraints.constrain(Size{width, viewportHeight_});
}

void ListViewWidget::arrange(const Rect& bounds)
{
    setBounds(bounds);
    viewportHeight_ = bounds.height;
    syncWindow(bounds.width);
    arrangeRows(bounds.width);
}

void ListViewWidget::paint(RenderContext& context)
{
    InputContext& input = context.input();

    if (input.hitTest(bounds()) && input.scrollY() != 0.0f) {
        scrollOffset_ = std::clamp(scrollOffset_ - input.scrollY() * scrollSpeed_, 0.0f, maxScroll());
        syncWindow(bounds().width);
        arrangeRows(bounds().width);
    }

    context.pushClipRect(bounds());
    for (Widget* row : children()) {
        row->paint(context);
    }
    context.popClipRect();

    paintScrollbar(context);
}

void ListViewWidget::paintScrollbar(RenderContext& context) const
{
    const float maxOffset = maxScroll();
    if (maxOffset <= 0.0f || viewportHeight_ <= 0.0f || bounds().width <= kScrollbarWidth + 2.0f) {
        return;
    }
    const Theme& theme = context.theme();
    const float trackHeight = bounds().height - 4.0f;
    const float thumbHeight = std::max(24.0f, trackHeight * (viewportHeight_ / contentHeight()));
    const float thumbY = bounds().y + 2.0f + (trackHeight - thumbHeight) * (scrollOffset_ / maxOffset);

    BoxStyle thumb;
    thumb.background = theme.textSecondary.withAlpha(0.45f);
    thumb.borderRadius = kScrollbarWidth * 0.5f;
    context.renderer().drawRect(
        Rect{bounds().right() - kScrollbarWidth - 2.0f, thumbY, kScrollbarWidth, thumbHeight}, thumb);
}

// Builder

ListView::ListView(std::size_t itemCount, float itemHeight, std::function<WidgetPtr(std::size_t)> itemBuilder)
    : itemCount_(itemCount), itemHeight_(itemHeight), itemBuilder_(std::move(itemBuilder))
{
}

ListView& ListView::scrollSpeed(float pixelsPerNotch)
{
    scrollSpeed_ = pixelsPerNotch;
    return *this;
}

ListView& ListView::key(WidgetKey widgetKey)
{
    key_ = std::move(widgetKey);
    return *this;
}

WidgetPtr ListView::build()
{
    auto widget = std::make_unique<ListViewWidget>(itemCount_, itemHeight_, std::move(itemBuilder_), scrollSpeed_);
    applyFlex(*widget);
    return detail::applyKey(std::move(widget), key_);
}

} // namespace auralis
