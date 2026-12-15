#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "auralis/auralis.hpp"
#include "support/MockRenderer.hpp"

using namespace auralis;
using auralis::test::Harness;

namespace {

class ProbeWidget final : public Widget {
public:
    explicit ProbeWidget(std::vector<std::string>& log) : log_(log) {}

    Size measure(const Constraints& constraints) override
    {
        ++measureCalls;
        return constraints.constrain(Size{20.0f, 20.0f});
    }

    void arrange(const Rect& bounds) override
    {
        ++arrangeCalls;
        setBounds(bounds);
        const float half = bounds.height * 0.5f;
        float offset = 0.0f;
        for (Widget* child : children()) {
            child->arrange(Rect{bounds.x, bounds.y + offset, bounds.width, half});
            offset += half;
        }
    }

    void paint(RenderContext& context) override
    {
        ++paintCalls;
        for (Widget* child : children()) {
            child->paint(context);
        }
    }

    void onMount() override { log_.push_back("mount:" + name); }
    void onUpdate() override { log_.push_back("update:" + name); }
    void onUnmount() override { log_.push_back("unmount:" + name); }

    std::string name = "probe";
    int measureCalls = 0;
    int arrangeCalls = 0;
    int paintCalls = 0;

private:
    std::vector<std::string>& log_;
};

} // namespace

TEST(WidgetTree, RootFillsViewport)
{
    Harness harness(Column({Text("A"), Text("B")}));

    harness.frame(Size{320.0f, 240.0f});

    EXPECT_EQ(harness.tree.root()->bounds(), (Rect{0.0f, 0.0f, 320.0f, 240.0f}));
    EXPECT_EQ(harness.tree.viewport(), (Size{320.0f, 240.0f}));
}

TEST(WidgetTree, RunsMeasureArrangeAndPaint)
{
    std::vector<std::string> log;
    auto parent = std::make_unique<ProbeWidget>(log);
    parent->name = "parent";
    auto first = std::make_unique<ProbeWidget>(log);
    first->name = "first";
    auto second = std::make_unique<ProbeWidget>(log);
    second->name = "second";
    ProbeWidget* firstPtr = first.get();
    ProbeWidget* secondPtr = second.get();
    parent->addChild(std::move(first));
    parent->addChild(std::move(second));
    ProbeWidget* parentPtr = parent.get();

    Harness harness(WidgetPtr{std::move(parent)});
    harness.frame(Size{120.0f, 80.0f});

    EXPECT_EQ(parentPtr->measureCalls, 1);
    EXPECT_EQ(parentPtr->arrangeCalls, 1);
    EXPECT_EQ(parentPtr->paintCalls, 1);
    EXPECT_EQ(firstPtr->arrangeCalls, 1);
    EXPECT_EQ(secondPtr->arrangeCalls, 1);
    EXPECT_EQ(firstPtr->paintCalls, 1);
    EXPECT_EQ(secondPtr->paintCalls, 1);
    EXPECT_EQ(firstPtr->bounds(), (Rect{0.0f, 0.0f, 120.0f, 40.0f}));
    EXPECT_EQ(secondPtr->bounds(), (Rect{0.0f, 40.0f, 120.0f, 40.0f}));
}

TEST(WidgetTree, MountsTopDownAndUnmountsBottomUp)
{
    std::vector<std::string> log;
    auto parent = std::make_unique<ProbeWidget>(log);
    parent->name = "parent";
    auto child = std::make_unique<ProbeWidget>(log);
    child->name = "child";
    parent->addChild(std::move(child));

    WidgetTree tree{WidgetPtr{std::move(parent)}};
    EXPECT_FALSE(tree.isMounted());

    tree.mount();
    EXPECT_TRUE(tree.isMounted());
    ASSERT_EQ(log.size(), 2u);
    EXPECT_EQ(log[0], "mount:parent");
    EXPECT_EQ(log[1], "mount:child");

    tree.mount();
    EXPECT_EQ(log.size(), 2u);

    tree.unmount();
    EXPECT_FALSE(tree.isMounted());
    ASSERT_EQ(log.size(), 4u);
    EXPECT_EQ(log[2], "unmount:child");
    EXPECT_EQ(log[3], "unmount:parent");
}

TEST(WidgetTree, UpdateWalksTheTree)
{
    std::vector<std::string> log;
    auto parent = std::make_unique<ProbeWidget>(log);
    parent->name = "parent";
    auto child = std::make_unique<ProbeWidget>(log);
    child->name = "child";
    parent->addChild(std::move(child));

    WidgetTree tree{WidgetPtr{std::move(parent)}};
    Theme theme = Theme::light();
    BuildContext context{theme};

    tree.update(context);

    ASSERT_EQ(log.size(), 2u);
    EXPECT_EQ(log[0], "update:parent");
    EXPECT_EQ(log[1], "update:child");
}

TEST(WidgetTree, ReplacingTheRootUnmountsTheOldTree)
{
    std::vector<std::string> log;
    auto first = std::make_unique<ProbeWidget>(log);
    first->name = "first";
    auto second = std::make_unique<ProbeWidget>(log);
    second->name = "second";

    WidgetTree tree{WidgetPtr{std::move(first)}};
    tree.mount();
    tree.setRoot(WidgetPtr{std::move(second)});

    EXPECT_FALSE(tree.isMounted());
    ASSERT_EQ(log.size(), 2u);
    EXPECT_EQ(log[1], "unmount:first");
}

TEST(WidgetTree, DestructorUnmountsMountedTree)
{
    std::vector<std::string> log;
    auto probe = std::make_unique<ProbeWidget>(log);
    probe->name = "probe";

    {
        WidgetTree tree{WidgetPtr{std::move(probe)}};
        tree.mount();
    }

    ASSERT_EQ(log.size(), 2u);
    EXPECT_EQ(log[0], "mount:probe");
    EXPECT_EQ(log[1], "unmount:probe");
}

TEST(WidgetTree, EmptyTreeIsSafe)
{
    WidgetTree tree;
    Theme theme = Theme::light();
    BuildContext buildContext{theme};
    auralis::test::MockRenderer renderer;
    InputContext input;
    RenderContext context{renderer, theme, input};

    tree.mount();
    tree.layout(Size{100.0f, 100.0f});
    tree.paint(context);
    tree.update(buildContext);
    tree.unmount();

    EXPECT_EQ(tree.root(), nullptr);
    EXPECT_TRUE(renderer.texts.empty());
    EXPECT_TRUE(renderer.rects.empty());
}
