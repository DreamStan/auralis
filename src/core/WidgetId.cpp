#include "auralis/core/WidgetId.hpp"

#include <atomic>

namespace auralis {

WidgetId WidgetId::generate()
{
    static std::atomic<Value> next{1};
    return WidgetId{next.fetch_add(1, std::memory_order_relaxed)};
}

} // namespace auralis
