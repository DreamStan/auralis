#pragma once

#include "auralis/core/Widget.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Centers its shrink wrapped child inside the space it is given. */
class Center : public WidgetBuilder<Center> {
public:
    explicit Center(WidgetSlot child);

    Center& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    WidgetSlot child_;
    WidgetKey key_;
};

} // namespace auralis
