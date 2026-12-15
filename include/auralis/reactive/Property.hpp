#pragma once

#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

#include "auralis/reactive/Binding.hpp"
#include "auralis/reactive/ObservableValue.hpp"
#include "auralis/reactive/ReactiveScheduler.hpp"
#include "auralis/reactive/detail/ObserverRegistry.hpp"

namespace auralis {

/**
 * Shared reactive state.
 *
 * `Property` handles are cheap and copyable; they all point at one state, so a
 * `Binding`, an adapter or a subscription never holds a dangling reference to a
 * destroyed `Property` object.
 */
template<typename T>
struct PropertyState {
    T value{};
    std::shared_ptr<detail::ObserverRegistry<T>> registry =
        std::make_shared<detail::ObserverRegistry<T>>();
};

namespace detail {

/**
 * Same-value suppression plus notification, shared with bidirectional links.
 *
 * The whole change runs inside one scheduler batch: observers (bound widgets,
 * bidirectional mirrors) may report their own dirtiness, and the UI layer still
 * sees a single "something changed" signal per assignment.
 */
template<typename T>
void setPropertyValue(PropertyState<T>& state, T value)
{
    if constexpr (IsEqualityComparable<T>::value) {
        if (state.value == value) {
            return;
        }
    }
    ReactiveScheduler& scheduler = ReactiveScheduler::shared();
    scheduler.batch([&] {
        state.value = std::move(value);
        state.registry->notify(state.value);
        // A property change means the UI is out of date: relayout and, in a
        // declarative (builder) session, rebuild + reconcile.
        scheduler.markDirty();
    });
}

} // namespace detail

/** `ObservableValue<T>` view of a `PropertyState<T>`. */
template<typename T>
class PropertyObservable final : public ObservableValue<T> {
public:
    explicit PropertyObservable(std::shared_ptr<PropertyState<T>> state) : state_(std::move(state)) {}

    T get() const override { return state_->value; }

    Subscription subscribe(std::function<void(const T&)> listener) override
    {
        return state_->registry->add(std::move(listener));
    }

private:
    std::shared_ptr<PropertyState<T>> state_;
};

/**
 * Read/write reactive value, the core of Phase 3.
 *
 * No mutex: properties are UI thread values. Background
 * threads must post their updates through `Application::post`.
 */
template<typename T>
class Property {
public:
    using ChangeFn = std::function<void(const T&)>;

    Property() = default;
    explicit Property(T initial)
    {
        state_->value = std::move(initial);
    }

    Property(const Property&) = default;
    Property& operator=(const Property&) = default;

    T get() const { return state_->value; }

    void set(T value)
    {
        // The local copy keeps the state (and its registry) alive for the whole
        // notification, even if a listener drops the last Property handle.
        const std::shared_ptr<PropertyState<T>> state = state_;
        detail::setPropertyValue(*state, std::move(value));
    }

    Property& operator=(T value)
    {
        set(std::move(value));
        return *this;
    }

    /** Type erased view for heterogeneous dependency lists. */
    std::shared_ptr<ObservableValue<T>> observable() const
    {
        return std::make_shared<PropertyObservable<T>>(state_);
    }

    /** Read only reactive expression over this property. */
    Binding<T> binding() const { return Binding<T>{observable()}; }

    /** Notified with the new value; the same value is never reported. */
    Subscription subscribe(ChangeFn listener) const
    {
        return state_->registry->add(std::move(listener));
    }

    /**
     * Keeps two properties in sync. The current value is pushed to `other` right
     * away; afterwards a change on either side updates the other one.
     *
     * Reentrancy is guarded, so the echo of a mirrored value cannot loop. Either
     * property may be destroyed first: the remaining side keeps working and the
     * dead direction becomes a no-op. Cancelling the returned subscription
     * unbinds both directions.
     */
    Subscription bindBidirectional(Property& other)
    {
        if (this == &other) {
            return Subscription{};
        }
        other.set(get());

        const std::shared_ptr<bool> updating = std::make_shared<bool>(false);
        const std::weak_ptr<PropertyState<T>> self = state_;
        const std::weak_ptr<PropertyState<T>> peer = other.state_;

        Subscription forward = state_->registry->add([updating, peer](const T& value) {
            if (*updating) {
                return;
            }
            *updating = true;
            if (const std::shared_ptr<PropertyState<T>> target = peer.lock()) {
                detail::setPropertyValue(*target, value);
            }
            *updating = false;
        });
        Subscription backward = other.state_->registry->add([updating, self](const T& value) {
            if (*updating) {
                return;
            }
            *updating = true;
            if (const std::shared_ptr<PropertyState<T>> target = self.lock()) {
                detail::setPropertyValue(*target, value);
            }
            *updating = false;
        });
        return Subscription::combine(std::move(forward), std::move(backward));
    }

private:
    std::shared_ptr<PropertyState<T>> state_ = std::make_shared<PropertyState<T>>();
};

} // namespace auralis
