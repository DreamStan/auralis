#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace auralis {

namespace detail {

/**
 * Shared cancellation slot.
 *
 * Either side may go first:
 *  - the observer cancels: the slot runs its cancel action exactly once;
 *  - the observed source is destroyed: the source detaches the slot, and a later
 *    cancel becomes a no-op.
 * Both paths are safe and idempotent, so a `Subscription` can never touch freed
 * memory and never removes an entry twice.
 */
class SubscriptionSlot {
public:
    using CancelFn = std::function<void()>;

    SubscriptionSlot() = default;
    explicit SubscriptionSlot(CancelFn cancel) : cancel_(std::move(cancel)) {}

    void cancel()
    {
        CancelFn cancel = std::move(cancel_);
        cancel_ = nullptr;
        if (cancel) {
            cancel();
        }
    }

    /** The source is gone: there is nothing left to remove. */
    void detach() { cancel_ = nullptr; }

    bool attached() const { return static_cast<bool>(cancel_); }

private:
    CancelFn cancel_;
};

} // namespace detail

/**
 * Move only RAII handle for one observer registration.
 * Destroying or cancelling it unsubscribes; a subscription whose source died
 * first becomes inert automatically.
 */
class Subscription {
public:
    Subscription() = default;
    explicit Subscription(std::shared_ptr<detail::SubscriptionSlot> slot) : slot_(std::move(slot)) {}

    Subscription(Subscription&& other) noexcept : slot_(std::move(other.slot_)) {}

    Subscription& operator=(Subscription&& other) noexcept
    {
        if (this != &other) {
            cancel();
            slot_ = std::move(other.slot_);
        }
        return *this;
    }

    Subscription(const Subscription&) = delete;
    Subscription& operator=(const Subscription&) = delete;

    ~Subscription() { cancel(); }

    void cancel()
    {
        if (slot_) {
            // Moving the slot out first keeps cancel() reentrant.
            const std::shared_ptr<detail::SubscriptionSlot> slot = std::move(slot_);
            slot_ = nullptr;
            slot->cancel();
        }
    }

    /** False when cancelled or when the observed source is already gone. */
    bool active() const { return slot_ && slot_->attached(); }

    /** One handle that cancels both subscriptions. */
    static Subscription combine(Subscription first, Subscription second)
    {
        std::vector<Subscription> subscriptions;
        subscriptions.reserve(2);
        subscriptions.push_back(std::move(first));
        subscriptions.push_back(std::move(second));
        return combine(std::move(subscriptions));
    }

    /** One handle that cancels every given subscription. */
    static Subscription combine(std::vector<Subscription> subscriptions)
    {
        auto owned = std::make_shared<std::vector<Subscription>>(std::move(subscriptions));
        if (owned->empty()) {
            return Subscription{};
        }
        return Subscription(std::make_shared<detail::SubscriptionSlot>([owned] {
            for (Subscription& subscription : *owned) {
                subscription.cancel();
            }
        }));
    }

private:
    std::shared_ptr<detail::SubscriptionSlot> slot_;
};

/** Small ownership helper for widgets or objects with several subscriptions. */
class SubscriptionList {
public:
    SubscriptionList() = default;
    SubscriptionList(const SubscriptionList&) = delete;
    SubscriptionList& operator=(const SubscriptionList&) = delete;

    void add(Subscription subscription) { subscriptions_.push_back(std::move(subscription)); }
    void clear() { subscriptions_.clear(); }

    bool empty() const { return subscriptions_.empty(); }
    std::size_t size() const { return subscriptions_.size(); }

private:
    std::vector<Subscription> subscriptions_;
};

/** Name that reads better at call sites that only scope subscriptions. */
using ScopedSubscriptions = SubscriptionList;

} // namespace auralis
