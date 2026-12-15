#pragma once

#include <functional>
#include <type_traits>
#include <utility>

#include "auralis/reactive/Subscription.hpp"

namespace auralis {

namespace detail {

/** True when `T` can be compared with `==`, used to suppress no-op notifications. */
template<typename T, typename = void>
struct IsEqualityComparable : std::false_type {};

template<typename T>
struct IsEqualityComparable<T,
                            std::void_t<decltype(std::declval<const T&>() == std::declval<const T&>())>>
    : std::true_type {};

} // namespace detail

/**
 * Non-template observer interface.
 *
 * It carries no value, so a heterogeneous dependency list (see `Computed`) can
 * hold properties of different types and only needs invalidation notifications.
 */
class Observable {
public:
    virtual ~Observable() = default;

    /** Called whenever the value may have changed. */
    virtual Subscription subscribeInvalidation(std::function<void()> listener) = 0;
};

/** Observable value of one type. */
template<typename T>
class ObservableValue : public Observable {
public:
    using ChangeFn = std::function<void(const T&)>;

    virtual T get() const = 0;

    /** Called with the new value; the same value is never reported twice. */
    virtual Subscription subscribe(ChangeFn listener) = 0;

    Subscription subscribeInvalidation(std::function<void()> listener) override
    {
        return subscribe([listener = std::move(listener)](const T&) { listener(); });
    }
};

} // namespace auralis
