#pragma once

namespace auralis {

/** Lifecycle hooks every widget inherits. Default implementations do nothing. */
class Lifecycle {
public:
    virtual ~Lifecycle() = default;

    virtual void onMount() {}
    virtual void onUpdate() {}
    virtual void onUnmount() {}
};

} // namespace auralis
