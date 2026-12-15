#include "auralis/reactive/ReactiveScheduler.hpp"

namespace auralis {

ReactiveScheduler& ReactiveScheduler::shared()
{
    static ReactiveScheduler scheduler;
    return scheduler;
}

void ReactiveScheduler::markDirty()
{
    dirty_ = true;
    if (batchDepth_ > 0) {
        deferred_ = true;
        return;
    }
    flush();
}

void ReactiveScheduler::flush()
{
    if (!dirty_) {
        return;
    }
    dirty_ = false;
    if (onDirty_) {
        onDirty_();
    }
}

} // namespace auralis
