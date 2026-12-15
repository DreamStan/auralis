#pragma once

#include "auralis/core/Widget.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Lets a child grow into the remaining main axis space of the parent Row/Column. */
class Expanded : public WidgetBuilder<Expanded> {
public:
    explicit Expanded(WidgetSlot child, float flex = 1.0f);

    Expanded& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    WidgetSlot child_;
    float flex_;
    WidgetKey key_;
};

/** Expanded without content: consumes free space. */
class Spacer : public WidgetBuilder<Spacer> {
public:
    explicit Spacer(float flex = 1.0f);

    Spacer& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    float flex_;
    WidgetKey key_;
};

} // namespace auralis
