#pragma once

#include <initializer_list>
#include <vector>

#include "auralis/core/Widget.hpp"
#include "auralis/layout/EdgeInsets.hpp"
#include "auralis/layout/FlexStyle.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Horizontal flex container. */
class Row : public WidgetBuilder<Row> {
public:
    explicit Row(std::initializer_list<WidgetSlot> children = {});
    /** Same, for dynamically assembled child lists (conditional widgets, lists). */
    explicit Row(std::vector<WidgetSlot> children);

    Row& spacing(float gap);
    Row& padding(const EdgeInsets& padding);
    Row& padding(float all);
    Row& align(AlignItems alignItems);
    Row& justify(JustifyContent justifyContent);
    Row& wrap(FlexWrap flexWrap);
    Row& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::vector<WidgetSlot> children_;
    FlexContainerStyle style_;
    WidgetKey key_;
};

} // namespace auralis
