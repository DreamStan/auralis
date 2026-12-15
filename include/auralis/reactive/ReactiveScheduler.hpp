#pragma once

#include <functional>
#include <utility>

namespace auralis {

/**
 * Batches "something reactive changed" signals and turns them into one repaint
 * request.
 *
 * `markDirty` outside a batch is dispatched immediately; inside `batch` the
 * signal is deferred until the outermost batch ends, so a property updated ten
 * times produces a single repaint request. `flush` drains a pending signal, and
 * `setOnDirty` is how `Application` hooks the scheduler to `requestFrame`.
 */
class ReactiveScheduler {
public:
    using DirtyCallback = std::function<void()>;

    ReactiveScheduler() = default;
    explicit ReactiveScheduler(DirtyCallback onDirty) : onDirty_(std::move(onDirty)) {}

    void setOnDirty(DirtyCallback onDirty) { onDirty_ = std::move(onDirty); }

    /** The process wide scheduler used by widgets; `Application` hooks its callback. */
    static ReactiveScheduler& shared();

    /** A reactive value changed: request a refresh (immediately, or at batch end). */
    void markDirty();

    /** Alias that reads well at call sites: `scheduler.schedule()`. */
    void schedule() { markDirty(); }

    /** Runs `work` and dispatches at most one signal for it. */
    template<typename Work>
    void batch(Work&& work)
    {
        ++batchDepth_;
        work();
        --batchDepth_;
        if (batchDepth_ == 0 && deferred_) {
            deferred_ = false;
            flush();
        }
    }

    /** Dispatches a pending signal, if any. Safe to call when nothing is dirty. */
    void flush();

    bool isDirty() const { return dirty_; }
    bool isBatching() const { return batchDepth_ > 0; }

private:
    DirtyCallback onDirty_;
    bool dirty_ = false;
    bool deferred_ = false;
    int batchDepth_ = 0;
};

} // namespace auralis
