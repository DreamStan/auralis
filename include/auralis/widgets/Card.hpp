#pragma once

#include <initializer_list>
#include <optional>
#include <vector>

#include "auralis/core/Widget.hpp"
#include "auralis/layout/EdgeInsets.hpp"
#include "auralis/styling/Color.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/**
 * Surface panel with a rounded border and an inner vertical column:
 * `Card({Text("Counter"), Text("0"), Button("Increment")})`.
 *
 * The background, radius and border default to the theme and can be overridden;
 * the column spacing and the panel padding are configurable.
 */
class Card : public WidgetBuilder<Card> {
public:
    explicit Card(WidgetSlot child);
    explicit Card(std::initializer_list<WidgetSlot> children);
    /** Same, for dynamically assembled child lists. */
    explicit Card(std::vector<WidgetSlot> children);

    Card& padding(const EdgeInsets& padding);
    Card& padding(float all);
    Card& spacing(float gap);
    Card& background(Color color);
    Card& borderRadius(float radius);
    Card& border(float width, Color color);
    Card& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::vector<WidgetSlot> children_;
    EdgeInsets padding_ = EdgeInsets::all(16.0f);
    float spacing_ = 8.0f;
    std::optional<Color> background_;
    std::optional<float> borderRadius_;
    float borderWidth_ = -1.0f;
    std::optional<Color> borderColor_;
    WidgetKey key_;
};

} // namespace auralis
