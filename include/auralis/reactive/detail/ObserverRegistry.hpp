#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "auralis/reactive/Subscription.hpp"

namespace auralis::detail {

/**
 * Observer list shared by every observable implementation.
 *
 * `Args...` is the notification signature: `const T&` for value observers,
 * nothing at all for pure invalidation listeners.
 *
 * Entries are keyed by id, so a `Subscription` can remove itself without holding
 * on to the registry (it only keeps a weak pointer), and notification iterates
 * over a *copy* of the callbacks: observers may subscribe or cancel while they
 * are being notified without invalidating the iteration.
 *
 * The registry must be owned by a `std::shared_ptr`.
 */
template<typename... Args>
class CallbackRegistry : public std::enable_shared_from_this<CallbackRegistry<Args...>> {
public:
    using ChangeFn = std::function<void(Args...)>;

    CallbackRegistry() = default;
    CallbackRegistry(const CallbackRegistry&) = delete;
    CallbackRegistry& operator=(const CallbackRegistry&) = delete;

    ~CallbackRegistry()
    {
        // The observed source died first: make sure the surviving subscriptions
        // can still be cancelled without touching this object.
        for (Entry& entry : entries_) {
            entry.slot->detach();
        }
    }

    Subscription add(ChangeFn listener)
    {
        const std::uint64_t id = nextId_++;
        const std::weak_ptr<CallbackRegistry> weak = this->weak_from_this();
        auto slot = std::make_shared<SubscriptionSlot>([weak, id] {
            if (const std::shared_ptr<CallbackRegistry> registry = weak.lock()) {
                registry->remove(id);
            }
        });
        entries_.push_back(Entry{id, std::move(listener), slot});
        return Subscription(std::move(slot));
    }

    void remove(std::uint64_t id)
    {
        for (auto it = entries_.begin(); it != entries_.end(); ++it) {
            if (it->id == id) {
                entries_.erase(it);
                return;
            }
        }
    }

    void notify(Args... args) const
    {
        if (entries_.empty()) {
            return;
        }
        std::vector<ChangeFn> snapshot;
        snapshot.reserve(entries_.size());
        for (const Entry& entry : entries_) {
            snapshot.push_back(entry.fn);
        }
        for (const ChangeFn& fn : snapshot) {
            if (fn) {
                fn(args...);
            }
        }
    }

    std::size_t size() const { return entries_.size(); }

private:
    struct Entry {
        std::uint64_t id = 0;
        ChangeFn fn{};
        std::shared_ptr<SubscriptionSlot> slot{};
    };

    std::vector<Entry> entries_;
    std::uint64_t nextId_ = 1;
};

/** Observers of value changes. */
template<typename T>
using ObserverRegistry = CallbackRegistry<const T&>;

/** Observers that only care that something changed. */
using InvalidationRegistry = CallbackRegistry<>;

} // namespace auralis::detail
