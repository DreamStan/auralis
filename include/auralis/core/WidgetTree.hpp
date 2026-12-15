#pragma once

#include <cstddef>

#include "auralis/core/BuildContext.hpp"
#include "auralis/core/Widget.hpp"
#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/rendering/RenderContext.hpp"

namespace auralis {

/** Owns the root widget and drives the measure -> arrange -> paint pipeline. */
class WidgetTree {
public:
    WidgetTree() = default;
    explicit WidgetTree(WidgetPtr root);
    ~WidgetTree();

    WidgetTree(const WidgetTree&) = delete;
    WidgetTree& operator=(const WidgetTree&) = delete;

    void setRoot(WidgetPtr root);
    Widget* root() const { return root_.get(); }

    const Size& viewport() const { return viewport_; }
    bool isMounted() const { return mounted_; }

    /** Runs `onMount` top down. */
    void mount();
    /** Runs `onUnmount` bottom up. */
    void unmount();
    void update(BuildContext& context);

    /**
     * Installs a freshly built tree, reusing whatever still matches.
     *
     * A node is reused when its concrete type and its key match the old node:
     * the old instance keeps its `WidgetId` and runtime state and receives the
     * new declarative props through `updateProps`. Children are matched by
     * explicit key first (so keyed lists can reorder, insert and remove) and by
     * type + position otherwise. New nodes are mounted top down, removed nodes
     * are unmounted bottom up and destroyed.
     *
     * @throws std::invalid_argument when two siblings share the same non-empty
     *         `WidgetKey`.
     */
    void reconcile(WidgetSlot incoming);

    /** Forces the next `layout` to measure and arrange again. */
    void markLayoutDirty() { layoutDirty_ = true; }
    /** False when the last layout result is still valid for this viewport. */
    bool isLayoutDirty() const { return layoutDirty_; }

    /** Measures against the viewport and arranges the root across the whole viewport. */
    void layout(Size viewport);
    void paint(RenderContext& context);

private:
    /** Type and key of `old` and `incoming` agree. */
    static bool matches(const Widget& oldWidget, const Widget& incoming);
    /** Reuses `old`, taking the props of `incoming` and reconciling the children. */
    void reconcileWidget(Widget& oldWidget, WidgetPtr incoming, bool lifecycle);
    /** Matches, reorders and replaces the children of a reused parent. */
    void reconcileChildren(Widget& oldParent, Widget& incomingParent, bool lifecycle);

    void mountSubtree(Widget& widget);
    void unmountSubtree(Widget& widget);

    WidgetPtr root_;
    Size viewport_{};
    bool mounted_ = false;
    bool layoutDirty_ = true;
};

} // namespace auralis
