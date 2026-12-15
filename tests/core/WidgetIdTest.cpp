#include <gtest/gtest.h>

#include <unordered_set>

#include "auralis/auralis.hpp"

using namespace auralis;

TEST(WidgetId, DefaultIsInvalid)
{
    const WidgetId id;
    EXPECT_FALSE(id.isValid());
    EXPECT_EQ(id.value(), 0u);
}

TEST(WidgetId, GeneratedIdsAreUnique)
{
    std::unordered_set<WidgetId> ids;
    for (int i = 0; i < 1000; ++i) {
        ids.insert(WidgetId::generate());
    }
    EXPECT_EQ(ids.size(), 1000u);
}

TEST(WidgetId, WidgetKeepsIdentityAcrossCalls)
{
    const WidgetPtr text = Text("Hello");
    const WidgetId id = text->id();
    EXPECT_TRUE(id.isValid());
    EXPECT_EQ(text->id().value(), id.value());
}

TEST(WidgetKey, DefaultIsEmpty)
{
    const WidgetKey key;
    EXPECT_TRUE(key.empty());
    EXPECT_FALSE(static_cast<bool>(key));
}

TEST(WidgetKey, StoresExplicitKey)
{
    const WidgetKey key = "dialog.confirm";
    EXPECT_FALSE(key.empty());
    EXPECT_EQ(key.value(), "dialog.confirm");
    EXPECT_EQ(Button("OK").key("dialog.confirm").build()->key().value(), "dialog.confirm");
}

TEST(WidgetKey, SameKeyOnDifferentWidgetsIsAllowed)
{
    const WidgetPtr first = Text("A").key("k").build();
    const WidgetPtr second = Text("B").key("k").build();
    EXPECT_EQ(first->key().value(), second->key().value());
    EXPECT_NE(first->id().value(), second->id().value());
}

TEST(Widget, AutoIdsAreDistinct)
{
    const WidgetPtr text = Text("A");
    const WidgetPtr button = Button("B");
    EXPECT_NE(text->id().value(), button->id().value());
}

TEST(Widget, FlexStyleIsMutable)
{
    const WidgetPtr widget = Text("A");
    widget->flexStyle().grow = 2.0f;
    widget->flexStyle().alignSelf = AlignSelf::Center;
    EXPECT_FLOAT_EQ(widget->flexStyle().grow, 2.0f);
    EXPECT_EQ(widget->flexStyle().alignSelf, AlignSelf::Center);
}
