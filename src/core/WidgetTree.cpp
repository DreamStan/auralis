#include "auralis/core/WidgetTree.hpp"

#include <stdexcept>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace auralis {

namespace {

void mountRecursive(Widget& widget)
{
    widget.onMount();
    for (Widget* child : widget.children()) {
        mountRecursive(*child);
    }
}

void unmountRecursive(Widget& widget)
{
    for (Widget* child : widget.children()) {
        unmountRecursive(*child);
    }
    widget.onUnmount();
}

} // namespace

WidgetTree::WidgetTree(WidgetPtr root) : root_(std::move(root)) {}

WidgetTree::~WidgetTree()
{
    if (mounted_) {
        unmount();
    }
}

void WidgetTree::setRoot(WidgetPtr root)
{
    if (mounted_) {
        unmount();
    }
    root_ = std::move(root);
    layoutDirty_ = true;
}

void WidgetTree::mount()
{
    if (!root_ || mounted_) {
        return;
    }
    mountRecursive(*root_);
    mounted_ = true;
}

void WidgetTree::unmount()
{
    if (!root_ || !mounted_) {
        return;
    }
    unmountRecursive(*root_);
    mounted_ = false;
}

void WidgetTree::update(BuildContext& context)
{
    if (root_) {
        root_->update(context);
    }
}

void WidgetTree::layout(Size viewport)
{
    if (!root_) {
        return;
    }
    if (viewport.width != viewport_.width || viewport.height != viewport_.height) {
        viewport_ = viewport;
        layoutDirty_ = true;
    }
    if (!layoutDirty_) {
        // Nothing changed: the previous measure/arrange result is still valid.
        return;
    }
    root_->measure(Constraints::loose(viewport_));
    root_->arrange(Rect{0.0f, 0.0f, viewport_.width, viewport_.height});
    layoutDirty_ = false;
}

void WidgetTree::paint(RenderContext& context)
{
    if (root_) {
        root_->paint(context);
    }
}

bool WidgetTree::matches(const Widget& oldWidget, const Widget& incoming)
{
    return typeid(oldWidget) == typeid(incoming) && oldWidget.key() == incoming.key();
}

void WidgetTree::mountSubtree(Widget& widget)
{
    mountRecursive(widget);
}

void WidgetTree::unmountSubtree(Widget& widget)
{
    unmountRecursive(widget);
}

void WidgetTree::reconcile(WidgetSlot incoming)
{
    WidgetPtr next = incoming.take();
    const bool lifecycle = mounted_;
    layoutDirty_ = true;

    if (!next) {
        if (root_) {
            if (lifecycle) {
                unmountSubtree(*root_);
            }
            root_.reset();
        }
        return;
    }

    if (!root_) {
        root_ = std::move(next);
        mountSubtree(*root_);
        mounted_ = true;
        return;
    }

    if (!lifecycle) {
        // Nobody has mounted the tree yet: reconcile silently, then mount the
        // finished tree exactly once.
        if (matches(*root_, *next)) {
            reconcileWidget(*root_, std::move(next), false);
        }
        else {
            root_ = std::move(next);
        }
        mountSubtree(*root_);
        mounted_ = true;
        return;
    }

    if (matches(*root_, *next)) {
        reconcileWidget(*root_, std::move(next), true);
    }
    else {
        unmountSubtree(*root_);
        root_ = std::move(next);
        mountSubtree(*root_);
    }
}

void WidgetTree::reconcileWidget(Widget& oldWidget, WidgetPtr incoming, bool lifecycle)
{
    if (!incoming) {
        return;
    }
    oldWidget.updateProps(*incoming);
    oldWidget.onUpdate();
    reconcileChildren(oldWidget, *incoming, lifecycle);
    // `incoming` is an empty shell at this point and is destroyed here.
}

void WidgetTree::reconcileChildren(Widget& oldParent, Widget& incomingParent, bool lifecycle)
{
    std::vector<WidgetPtr> incomingChildren = incomingParent.takeChildren();

    // Explicit keys must be unique among siblings. Validated
    // before the old children are touched, so a rejected tree changes nothing.
    std::unordered_set<std::string> seenKeys;
    for (const WidgetPtr& child : incomingChildren) {
        if (!child || child->key().empty()) {
            continue;
        }
        if (!seenKeys.insert(child->key().value()).second) {
            throw std::invalid_argument("duplicate WidgetKey \"" + child->key().value() +
                                        "\" among sibling widgets");
        }
    }

    std::vector<WidgetPtr> oldChildren = oldParent.takeChildren();
    std::unordered_map<std::string, std::size_t> keyedOld;
    for (std::size_t index = 0; index < oldChildren.size(); ++index) {
        const WidgetPtr& child = oldChildren[index];
        if (child && !child->key().empty()) {
            keyedOld.emplace(child->key().value(), index);
        }
    }

    std::vector<bool> consumed(oldChildren.size(), false);
    std::vector<WidgetPtr> result;
    result.reserve(incomingChildren.size());

    for (WidgetPtr& incomingChild : incomingChildren) {
        if (!incomingChild) {
            continue;
        }

        WidgetPtr match;
        if (!incomingChild->key().empty()) {
            // Keyed children keep their identity across reorder/insert/remove.
            const auto found = keyedOld.find(incomingChild->key().value());
            if (found != keyedOld.end() && !consumed[found->second] &&
                matches(*oldChildren[found->second], *incomingChild)) {
                consumed[found->second] = true;
                match = std::move(oldChildren[found->second]);
            }
        }
        else {
            // Unkeyed children fall back to the first unused child of the same type.
            for (std::size_t index = 0; index < oldChildren.size(); ++index) {
                if (consumed[index] || !oldChildren[index] || !oldChildren[index]->key().empty()) {
                    continue;
                }
                if (!matches(*oldChildren[index], *incomingChild)) {
                    continue;
                }
                consumed[index] = true;
                match = std::move(oldChildren[index]);
                break;
            }
        }

        if (match) {
            reconcileWidget(*match, std::move(incomingChild), lifecycle);
            result.push_back(std::move(match));
        }
        else {
            if (lifecycle) {
                mountSubtree(*incomingChild);
            }
            result.push_back(std::move(incomingChild));
        }
    }

    for (std::size_t index = 0; index < oldChildren.size(); ++index) {
        if (!consumed[index] && oldChildren[index] && lifecycle) {
            unmountSubtree(*oldChildren[index]);
        }
    }

    oldParent.setChildren(std::move(result));
}

} // namespace auralis
