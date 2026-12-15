#pragma once

#include <initializer_list>
#include <vector>

#include "auralis/core/Widget.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Overlays its children in declaration order: the first child is painted first,
 * later children paint on top of it.
 *
 * A child that fills the stack (anything that is not a `Positioned`) is arranged
 * across the whole stack area; a `Positioned` child is placed at its offset and
 * keeps its own size.
 */
class Stack : public WidgetBuilder<Stack> {
public:
    explicit Stack(std::initializer_list<WidgetSlot> children = {});
    /** Same, for dynamically assembled child lists. */
    explicit Stack(std::vector<WidgetSlot> children);

    Stack& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::vector<WidgetSlot> children_;
    WidgetKey key_;
};

/** Stack child with an explicit offset relative to the stack's top left corner. */
class Positioned : public WidgetBuilder<Positioned> {
public:
    Positioned(WidgetSlot child, float x, float y);

    Positioned& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    WidgetSlot child_;
    float x_;
    float y_;
    WidgetKey key_;
};

} // namespace auralis
