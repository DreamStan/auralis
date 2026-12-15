#pragma once

#include <functional>
#include <initializer_list>
#include <memory>
#include <utility>
#include <vector>

#include "auralis/reactive/Binding.hpp"
#include "auralis/reactive/ObservableValue.hpp"
#include "auralis/reactive/detail/ObserverRegistry.hpp"

namespace auralis {

/**
 * Derived value with explicit dependencies, dirty marking and lazy evaluation.
 *
 * Dependencies are given up front (`Computed` does not track reads implicitly).
 * When a dependency changes the computed value is only marked dirty; the next
 * `get()` recomputes and caches. Value subscribers are served eagerly: with at
 * least one subscriber the invalidation recomputes right away and notifies only
 * when the result really changed, so `Computed` can drive a widget repaint.
 *
 * Instances are always owned by a `std::shared_ptr` (`create` guarantees it).
 */
template<typename T>
class Computed final : public ObservableValue<T>, public std::enable_shared_from_this<Computed<T>> {
public:
    using Ptr = std::shared_ptr<Computed<T>>;
    using ChangeFn = std::function<void(const T&)>;

    static Ptr create(std::function<T()> compute,
                      std::initializer_list<std::shared_ptr<Observable>> dependencies)
    {
        return create(std::move(compute),
                      std::vector<std::shared_ptr<Observable>>(dependencies));
    }

    static Ptr create(std::function<T()> compute, std::vector<std::shared_ptr<Observable>> dependencies)
    {
        Ptr computed(new Computed(std::move(compute), std::move(dependencies)));
        computed->listen();
        return computed;
    }

    T get() const override
    {
        if (!dirty_ && hasValue_) {
            return cache_;
        }
        recompute();
        return cache_;
    }

    Subscription subscribe(ChangeFn listener) override
    {
        return registry_->add(std::move(listener));
    }

    /**
     * Invalidation only: no recompute, no value. This is how one `Computed`
     * depends on another, so a chain of derived values propagates dirtiness
     * lazily instead of recomputing on every dependency change.
     */
    Subscription subscribeInvalidation(std::function<void()> listener) override
    {
        return invalidation_->add(std::move(listener));
    }

    Binding<T> binding() { return Binding<T>(this->shared_from_this()); }
    std::shared_ptr<ObservableValue<T>> observable() { return this->shared_from_this(); }

    bool isDirty() const { return dirty_; }
    bool hasValue() const { return hasValue_; }

private:
    Computed(std::function<T()> compute, std::vector<std::shared_ptr<Observable>> dependencies)
        : compute_(std::move(compute)),
          dependencies_(std::move(dependencies)),
          registry_(std::make_shared<detail::ObserverRegistry<T>>()),
          invalidation_(std::make_shared<detail::InvalidationRegistry>())
    {
    }

    void listen()
    {
        const std::weak_ptr<Computed<T>> weak = this->weak_from_this();
        for (const std::shared_ptr<Observable>& dependency : dependencies_) {
            if (!dependency) {
                continue;
            }
            dependencySubscriptions_.push_back(dependency->subscribeInvalidation([weak] {
                if (const Ptr self = weak.lock()) {
                    self->onDependencyChanged();
                }
            }));
        }
    }

    void onDependencyChanged()
    {
        dirty_ = true;
        // Tell derived computeds first: they only become dirty in turn, so the
        // whole chain stays lazy.
        invalidation_->notify();
        if (dirty_ && registry_->size() > 0) {
            // Somebody wants pushed values: recompute now, notify only on change.
            recompute();
        }
    }

    void recompute() const
    {
        T next = compute_();
        dirty_ = false;
        if (!hasValue_) {
            cache_ = std::move(next);
            hasValue_ = true;
            return;
        }
        if constexpr (detail::IsEqualityComparable<T>::value) {
            if (cache_ == next) {
                return;
            }
        }
        cache_ = std::move(next);
        registry_->notify(cache_);
    }

    std::function<T()> compute_;
    std::vector<std::shared_ptr<Observable>> dependencies_;
    std::vector<Subscription> dependencySubscriptions_;
    std::shared_ptr<detail::ObserverRegistry<T>> registry_;
    std::shared_ptr<detail::InvalidationRegistry> invalidation_;

    mutable T cache_{};
    mutable bool dirty_ = true;
    mutable bool hasValue_ = false;
};

} // namespace auralis
