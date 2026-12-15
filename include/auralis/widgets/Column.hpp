#pragma once

#include <initializer_list>
#include <vector>

#include "auralis/core/Widget.hpp"
#include "auralis/layout/EdgeInsets.hpp"
#include "auralis/layout/FlexStyle.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Vertical flex container. */
class Column : public WidgetBuilder<Column> {
public:
    explicit Column(std::initializer_list<WidgetSlot> children = {});
    /** Same, for dynamically assembled child lists (conditional widgets, lists). */
    explicit Column(std::vector<WidgetSlot> children);

    Column& spacing(float gap);
    Column& padding(const EdgeInsets& padding);
    Column& padding(float all);
    Column& align(AlignItems alignItems);
    Column& justify(JustifyContent justifyContent);
    Column& wrap(FlexWrap flexWrap);
    Column& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::vector<WidgetSlot> children_;
    FlexContainerStyle style_;
    WidgetKey key_;
};

} // namespace auralis
