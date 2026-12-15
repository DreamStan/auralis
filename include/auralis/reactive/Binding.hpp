#pragma once

#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

#include "auralis/reactive/ObservableValue.hpp"

namespace auralis {

template<typename T>
class Binding;

namespace detail {

/**
 * `Binding<T>` -> `Binding<U>` adapter.
 *
 * The subscription callback captures the map functor and the listener, never
 * `this`, so the adapter may be destroyed while an upstream subscription is
 * still alive.
 */
template<typename T, typename U>
class MappedObservable final : public ObservableValue<U> {
public:
    MappedObservable(Binding<T> upstream, std::function<U(const T&)> map)
        : upstream_(std::move(upstream)), map_(std::move(map))
    {
    }

    U get() const override { return map_(upstream_.get()); }

    Subscription subscribe(std::function<void(const U&)> listener) override
    {
        std::shared_ptr<U> last = std::make_shared<U>(get());
        std::function<U(const T&)> map = map_;
        return upstream_.subscribe(
            [map, last, listener = std::move(listener)](const T& value) {
                U next = map(value);
                if constexpr (IsEqualityComparable<U>::value) {
                    if (*last == next) {
                        return;
                    }
                }
                *last = std::move(next);
                listener(*last);
            });
    }

private:
    Binding<T> upstream_;
    std::function<U(const T&)> map_;
};

} // namespace detail

/**
 * Read only reactive expression: a handle on an `ObservableValue<T>`.
 * Lightweight value semantics; `map` derives a new binding that follows the
 * upstream value.
 */
template<typename T>
class Binding {
public:
    using ChangeFn = std::function<void(const T&)>;

    Binding() = default;
    explicit Binding(std::shared_ptr<ObservableValue<T>> source) : source_(std::move(source)) {}

    T get() const { return source_ ? source_->get() : T{}; }

    bool valid() const { return static_cast<bool>(source_); }

    std::shared_ptr<ObservableValue<T>> observable() const { return source_; }

    /** Cancelling the returned subscription stops listener updates only. */
    Subscription subscribe(ChangeFn listener) const
    {
        if (!source_) {
            return Subscription{};
        }
        return source_->subscribe(std::move(listener));
    }

    /**
     * Derives a new binding. Chains: `count.binding().map(f).map(g)`.
     * The map functor runs once per read and, for subscribers, once per upstream
     * change; an unchanged mapped value is not reported.
     */
    template<typename F>
    Binding<std::invoke_result_t<F&, const T&>> map(F&& fn) const;

private:
    std::shared_ptr<ObservableValue<T>> source_;
};

template<typename T>
template<typename F>
auto Binding<T>::map(F&& fn) const -> Binding<std::invoke_result_t<F&, const T&>>
{
    using U = std::invoke_result_t<F&, const T&>;
    return Binding<U>(std::make_shared<detail::MappedObservable<T, U>>(
        *this, std::function<U(const T&)>(std::forward<F>(fn))));
}

} // namespace auralis
