// Phase 4: widget reconciliation, stable identity, lifecycle and the layout
// cache. Headless, no BUI/ImGui.
#include <memory>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "auralis/auralis.hpp"
#include "support/MockRenderer.hpp"

using namespace auralis;
using auralis::test::Harness;

namespace {

/** Lifecycle log shared by the probe widgets. */
struct Events {
    static inline std::vector<std::string> log;
    static void reset() { log.clear(); }
};

/** Reusable probe: records lifecycle, keeps custom runtime state. */
class Probe final : public Widget {
public:
    explicit Probe(std::string name) : name_(std::move(name)) {}

    void updateProps(Widget& incoming) override
    {
        Widget::updateProps(incoming);
        name_ = std::move(static_cast<Probe&>(incoming).name_);
        ++propUpdates;
    }

    Size measure(const Constraints& constraints) override
    {
        ++measureCalls;
        return constraints.constrain(Size{20.0f, 12.0f});
    }
    void arrange(const Rect& bounds) override { setBounds(bounds); }
    void paint(RenderContext&) override {}

    void onMount() override { Events::log.push_back("mount:" + name_); }
    void onUpdate() override { Events::log.push_back("update:" + name_); }
    void onUnmount() override { Events::log.push_back("unmount:" + name_); }

    const std::string& name() const { return name_; }

    /** Custom runtime state that reconciliation must preserve. */
    int custom = 0;
    int propUpdates = 0;
    int measureCalls = 0;

private:
    std::string name_;
};

/** A different concrete type, so the root cannot be reused. */
class OtherProbe final : public Widget {
public:
    explicit OtherProbe(std::string name) : name_(std::move(name)) {}

    Size measure(const Constraints& constraints) override
    {
        return constraints.constrain(Size{20.0f, 12.0f});
    }
    void arrange(const Rect& bounds) override { setBounds(bounds); }
    void paint(RenderContext&) override {}

    void onMount() override { Events::log.push_back("mount:" + name_); }
    void onUnmount() override { Events::log.push_back("unmount:" + name_); }

private:
    std::string name_;
};

/** Widget used to observe the Application builder mode. */
class Tracked final : public Widget {
public:
    explicit Tracked(std::string label) : label_(std::move(label)) {}

    void updateProps(Widget& incoming) override
    {
        Widget::updateProps(incoming);
        label_ = std::move(static_cast<Tracked&>(incoming).label_);
        ++reused;
        reusedIds.push_back(id());
    }

    Size measure(const Constraints& constraints) override
    {
        return constraints.constrain(Size{60.0f, 12.0f});
    }
    void arrange(const Rect& bounds) override { setBounds(bounds); }
    void paint(RenderContext&) override {}

    void onMount() override
    {
        ++mounts;
        mountedIds.push_back(id());
    }
    void onUnmount() override { ++unmounts; }

    static inline int mounts = 0;
    static inline int unmounts = 0;
    static inline int reused = 0;
    static inline std::vector<WidgetId> mountedIds;
    static inline std::vector<WidgetId> reusedIds;

    static void reset()
    {
        mounts = 0;
        unmounts = 0;
        reused = 0;
        mountedIds.clear();
        reusedIds.clear();
    }

private:
    std::string label_;
};

WidgetPtr probe(const std::string& name, const char* key = nullptr)
{
    auto widget = std::make_unique<Probe>(name);
    if (key != nullptr) {
        widget->setKey(WidgetKey{key});
    }
    return widget;
}

WidgetPtr makeRow(std::initializer_list<WidgetSlot> children)
{
    return Row(children).build();
}

/** Minimal headless backend so the Application builder mode can be tested. */
class MockBackend final : public PlatformBackend {
public:
    MockBackend() { last = this; }

    Renderer& renderer() override { return renderer_; }
    InputContext& input() override { return input_; }
    void syncInput() override {}
    bool supportsWindow() const override { return false; }
    bool run(const WindowOptions&, const FrameCallback&) override { return false; }

    HeadlessResult renderHeadless(const WindowOptions& options,
                                  int frames,
                                  const FrameCallback& frame) override
    {
        HeadlessResult result;
        result.size = options.size;
        result.frames = frames;
        for (int index = 0; index < frames; ++index) {
            if (onFrame) {
                onFrame(index);
            }
            frame(options.size);
        }
        result.paintedPixels = renderer_.texts.size();
        result.summary = "mock backend";
        return result;
    }

    bool savePng(const std::string&) override { return true; }
    void requestFrame() override { ++repaintRequests; }

    static inline MockBackend* last = nullptr;
    std::function<void(int)> onFrame;
    int repaintRequests = 0;

private:
    auralis::test::MockRenderer renderer_;
    InputContext input_;
};

} // namespace

// --- Root reconciliation --------------------------------------------------

TEST(Reconciliation, SameTypeRootIsReused)
{
    Events::reset();
    WidgetTree tree;
    auto root = std::make_unique<Probe>("root");
    Probe* rootPtr = root.get();
    const WidgetId id = rootPtr->id();

    tree.setRoot(std::move(root));
    tree.mount();
    EXPECT_EQ(Events::log, (std::vector<std::string>{"mount:root"}));
    Events::reset();

    tree.reconcile(WidgetSlot{std::make_unique<Probe>("root")});

    EXPECT_EQ(tree.root(), rootPtr);
    EXPECT_EQ(rootPtr->id(), id);
    EXPECT_EQ(Events::log, (std::vector<std::string>{"update:root"}));
}

TEST(Reconciliation, ReusedRootTakesTheNewProps)
{
    Events::reset();
    WidgetTree tree;
    auto root = std::make_unique<Probe>("before");
    Probe* rootPtr = root.get();
    const WidgetId id = rootPtr->id();
    rootPtr->custom = 7;
    tree.setRoot(std::move(root));
    tree.mount();
    Events::reset();

    tree.reconcile(WidgetSlot{std::make_unique<Probe>("after")});

    EXPECT_EQ(rootPtr->id(), id);
    EXPECT_EQ(rootPtr->name(), "after");
    EXPECT_EQ(rootPtr->custom, 7); // runtime state survives
    EXPECT_EQ(rootPtr->propUpdates, 1);
}

TEST(Reconciliation, DifferentRootTypeReplacesTheWholeTree)
{
    Events::reset();
    WidgetTree tree;
    auto root = std::make_unique<Probe>("root");
    root->addChild(std::make_unique<Probe>("child"));
    tree.setRoot(std::move(root));
    tree.mount();
    Events::reset();

    tree.reconcile(WidgetSlot{std::make_unique<OtherProbe>("other")});

    EXPECT_NE(dynamic_cast<OtherProbe*>(tree.root()), nullptr);
    EXPECT_EQ(Events::log,
              (std::vector<std::string>{"unmount:child", "unmount:root", "mount:other"}));
}

TEST(Reconciliation, EmptyIncomingUnmountsTheTree)
{
    Events::reset();
    WidgetTree tree;
    tree.setRoot(std::make_unique<Probe>("root"));
    tree.mount();
    Events::reset();

    tree.reconcile(WidgetSlot{});

    EXPECT_EQ(tree.root(), nullptr);
    EXPECT_EQ(Events::log, (std::vector<std::string>{"unmount:root"}));
}

TEST(Reconciliation, FreshTreeIsMountedByReconcile)
{
    Events::reset();
    WidgetTree tree;

    tree.reconcile(WidgetSlot{makeRow({probe("A"), probe("B")})});

    EXPECT_TRUE(tree.isMounted());
    EXPECT_EQ(Events::log, (std::vector<std::string>{"mount:A", "mount:B"}));
}

// --- Child reconciliation -------------------------------------------------

TEST(Reconciliation, KeyedReorderReusesInstances)
{
    Events::reset();
    WidgetTree tree;
    tree.setRoot(makeRow({probe("A", "a"), probe("B", "b"), probe("C", "c")}));
    tree.mount();

    const auto& initial = tree.root()->children();
    ASSERT_EQ(initial.size(), 3u);
    auto* oldA = static_cast<Probe*>(initial[0]);
    auto* oldB = static_cast<Probe*>(initial[1]);
    auto* oldC = static_cast<Probe*>(initial[2]);
    oldA->custom = 42;
    const WidgetId idA = oldA->id();
    const WidgetId idC = oldC->id();
    Events::reset();

    // [A, B, C] -> [C, A, D]
    tree.reconcile(WidgetSlot{
        makeRow({probe("C", "c"), probe("A", "a"), probe("D", "d")})});

    const auto& children = tree.root()->children();
    ASSERT_EQ(children.size(), 3u);
    EXPECT_EQ(children[0], oldC);
    EXPECT_EQ(children[1], oldA);
    EXPECT_EQ(children[0]->id(), idC);
    EXPECT_EQ(children[1]->id(), idA);
    EXPECT_EQ(oldA->custom, 42); // internal state kept
    EXPECT_EQ(children[2]->key().value(), "d");

    // B was removed, D added, A and C only updated
    EXPECT_EQ(Events::log,
              (std::vector<std::string>{"update:C", "update:A", "mount:D", "unmount:B"}));
    (void)oldB;
}

TEST(Reconciliation, KeyedInsertAndRemoveKeepOrder)
{
    Events::reset();
    WidgetTree tree;
    tree.setRoot(makeRow({probe("B", "b")}));
    tree.mount();
    Probe* oldB = static_cast<Probe*>(tree.root()->children().front());
    Events::reset();

    tree.reconcile(WidgetSlot{makeRow({probe("A", "a"), probe("B", "b")})});
    const auto& added = tree.root()->children();
    ASSERT_EQ(added.size(), 2u);
    EXPECT_EQ(added[0]->key().value(), "a");
    EXPECT_EQ(added[1], oldB);

    Events::reset();
    tree.reconcile(WidgetSlot{makeRow({probe("B", "b")})});
    const auto& removed = tree.root()->children();
    ASSERT_EQ(removed.size(), 1u);
    EXPECT_EQ(removed[0], oldB);
    EXPECT_EQ(Events::log, (std::vector<std::string>{"update:B", "unmount:A"}));
}

TEST(Reconciliation, UnkeyedChildrenMatchByTypeAndPosition)
{
    Events::reset();
    WidgetTree tree;
    tree.setRoot(makeRow({probe("first"), probe("second")}));
    tree.mount();
    Probe* first = static_cast<Probe*>(tree.root()->children()[0]);
    Probe* second = static_cast<Probe*>(tree.root()->children()[1]);
    Events::reset();

    tree.reconcile(WidgetSlot{makeRow({probe("first"), probe("second")})});

    EXPECT_EQ(tree.root()->children()[0], first);
    EXPECT_EQ(tree.root()->children()[1], second);
    EXPECT_EQ(Events::log,
              (std::vector<std::string>{"update:first", "update:second"}));
}

TEST(Reconciliation, DuplicateSiblingKeysAreRejected)
{
    Events::reset();
    WidgetTree tree;
    tree.setRoot(makeRow({probe("A", "a"), probe("B", "b")}));
    tree.mount();
    Events::reset();

    auto duplicate = makeRow({probe("C", "same"), probe("D", "same")});

    EXPECT_THROW(tree.reconcile(WidgetSlot{std::move(duplicate)}), std::invalid_argument);

    // The running tree is untouched: nothing was unmounted, order is unchanged.
    ASSERT_EQ(tree.root()->children().size(), 2u);
    EXPECT_EQ(tree.root()->children()[0]->key().value(), "a");
    EXPECT_EQ(tree.root()->children()[1]->key().value(), "b");
    EXPECT_TRUE(Events::log.empty());
}

TEST(Reconciliation, ConditionalChildMountsAndUnmounts)
{
    Events::reset();
    WidgetTree tree;
    tree.setRoot(makeRow({probe("A"), probe("details", "details")}));
    tree.mount();
    const WidgetId detailsId = tree.root()->children()[1]->id();
    Probe* a = static_cast<Probe*>(tree.root()->children()[0]);
    Events::reset();

    // hidden
    tree.reconcile(WidgetSlot{makeRow({probe("A")})});
    EXPECT_EQ(tree.root()->children().size(), 1u);
    EXPECT_EQ(tree.root()->children()[0], a);
    EXPECT_EQ(Events::log, (std::vector<std::string>{"update:A", "unmount:details"}));

    // shown again: a new instance, A is still the same one
    Events::reset();
    tree.reconcile(WidgetSlot{makeRow({probe("A"), probe("details", "details")})});
    ASSERT_EQ(tree.root()->children().size(), 2u);
    EXPECT_EQ(tree.root()->children()[0], a);
    EXPECT_NE(tree.root()->children()[1]->id(), detailsId);
    EXPECT_EQ(Events::log, (std::vector<std::string>{"update:A", "mount:details"}));
}

TEST(Reconciliation, KeyedChildIgnoresPositionWhenTheTypeDiffers)
{
    Events::reset();
    WidgetTree tree;
    tree.setRoot(makeRow({probe("A", "a")}));
    tree.mount();
    Events::reset();

    // Same key, different concrete type: not reusable, so it is replaced.
    auto other = std::make_unique<OtherProbe>("other");
    other->setKey(WidgetKey{"a"});
    tree.reconcile(WidgetSlot{makeRow({WidgetSlot{std::move(other)}})});

    EXPECT_NE(dynamic_cast<OtherProbe*>(tree.root()->children().front()), nullptr);
    EXPECT_EQ(Events::log, (std::vector<std::string>{"mount:other", "unmount:A"}));
}

// --- Props update on reuse ------------------------------------------------

TEST(Reconciliation, TextPropsUpdateOnReuse)
{
    auralis::test::MockRenderer renderer;
    Theme theme = Theme::light();
    InputContext input;
    RenderContext context{renderer, theme, input};

    WidgetTree tree;
    auto oldRoot = Column({Text("hello").fontSize(12)}).build();
    Widget* text = oldRoot->children().front();
    const WidgetId id = text->id();
    tree.setRoot(std::move(oldRoot));
    tree.mount();

    tree.reconcile(WidgetSlot{Column({Text("world").fontSize(20).bold()}).build()});

    ASSERT_EQ(tree.root()->children().size(), 1u);
    EXPECT_EQ(tree.root()->children().front(), text);
    EXPECT_EQ(tree.root()->children().front()->id(), id);

    tree.layout(Size{200.0f, 100.0f});
    tree.paint(context);

    ASSERT_EQ(renderer.texts.size(), 1u);
    EXPECT_EQ(renderer.texts[0].text, "world");
    EXPECT_FLOAT_EQ(renderer.texts[0].style.fontSize, 20.0f);
    EXPECT_EQ(renderer.texts[0].style.fontWeight, FontWeight::Bold);
}

TEST(Reconciliation, BoundTextKeepsFollowingThePropertyAfterReuse)
{
    Property<std::string> name{"A"};
    Harness harness(Column({Text(name.binding())}).build());

    harness.frame(Size{200.0f, 80.0f});
    ASSERT_FALSE(harness.renderer.texts.empty());
    EXPECT_EQ(harness.renderer.texts.back().text, "A");

    harness.tree.reconcile(WidgetSlot{Column({Text(name.binding())}).build()});
    name.set("B");
    harness.frame(Size{200.0f, 80.0f});
    EXPECT_EQ(harness.renderer.texts.back().text, "B");
}

TEST(Reconciliation, ButtonPropsUpdateOnReuse)
{
    int oldCalls = 0;
    int newCalls = 0;
    Harness harness(
        Row({Button("old").onClick([&oldCalls] { ++oldCalls; }).enabled(false)}).build());
    harness.frame(Size{300.0f, 120.0f});

    Widget* button = harness.tree.root()->children().front();
    const WidgetId id = button->id();

    harness.tree.reconcile(WidgetSlot{
        Row({Button("new").onClick([&newCalls] { ++newCalls; })}).build()});
    EXPECT_EQ(harness.tree.root()->children().front(), button);
    EXPECT_EQ(button->id(), id);

    harness.frame(Size{300.0f, 120.0f});
    ASSERT_FALSE(harness.renderer.texts.empty());
    EXPECT_EQ(harness.renderer.texts.back().text, "new");

    // the fresh callback is installed, the old one is gone
    harness.click(button->bounds().center());
    harness.frame(Size{300.0f, 120.0f});
    EXPECT_EQ(oldCalls, 0);
    EXPECT_EQ(newCalls, 1);

    // reusing the same instance with enabled = false disables it again
    harness.tree.reconcile(WidgetSlot{
        Row({Button("new").onClick([&newCalls] { ++newCalls; }).enabled(false)}).build()});
    harness.frame(Size{300.0f, 120.0f});
    harness.click(button->bounds().center());
    EXPECT_EQ(newCalls, 1);
}

TEST(Reconciliation, ContainerStyleUpdatesOnReuse)
{
    Harness harness(
        Container(SizedBox(10, 10)).padding(4.0f).background(Color::Red).borderRadius(2.0f).build());
    harness.frame(Size{100.0f, 100.0f});

    Widget* box = harness.tree.root();
    const WidgetId id = box->id();
    ASSERT_EQ(harness.renderer.rects.size(), 1u);
    EXPECT_EQ(harness.renderer.rects[0].style.background, Color::Red);

    harness.tree.reconcile(WidgetSlot{Container(SizedBox(10, 10))
                                          .padding(8.0f)
                                          .background(Color::Blue)
                                          .borderRadius(6.0f)
                                          .build()});
    harness.frame(Size{100.0f, 100.0f});

    EXPECT_EQ(harness.tree.root(), box);
    EXPECT_EQ(box->id(), id);
    ASSERT_FALSE(harness.renderer.rects.empty());
    EXPECT_EQ(harness.renderer.rects[0].style.background, Color::Blue);
    EXPECT_FLOAT_EQ(harness.renderer.rects[0].style.borderRadius, 6.0f);
    // the child picks up the new padding: 100 - 2 * 8
    EXPECT_EQ(box->children().front()->bounds(), (Rect{8.0f, 8.0f, 84.0f, 84.0f}));
}

TEST(Reconciliation, RowSpacingUpdatesOnReuse)
{
    Harness harness(Row({SizedBox(10, 10), SizedBox(10, 10)}).spacing(5.0f).build());
    harness.frame(Size{200.0f, 100.0f});
    Widget* firstChild = harness.tree.root()->children()[0];
    EXPECT_FLOAT_EQ(harness.tree.root()->children()[1]->bounds().x, 15.0f);

    harness.tree.reconcile(
        WidgetSlot{Row({SizedBox(10, 10), SizedBox(10, 10)}).spacing(30.0f).build()});
    harness.frame(Size{200.0f, 100.0f});

    EXPECT_EQ(harness.tree.root()->children()[0], firstChild);
    EXPECT_FLOAT_EQ(harness.tree.root()->children()[1]->bounds().x, 40.0f);
}

TEST(Reconciliation, FlexStyleUpdatesOnReuse)
{
    WidgetTree tree;
    auto oldRoot = makeRow({probe("A"), probe("B")});
    Probe* probeA = static_cast<Probe*>(oldRoot->children()[0]);
    tree.setRoot(std::move(oldRoot));
    tree.mount();

    auto incomingA = probe("A");
    incomingA->flexGrow(3.0f);
    tree.reconcile(WidgetSlot{makeRow({std::move(incomingA), probe("B")})});

    EXPECT_EQ(tree.root()->children()[0], probeA);
    EXPECT_FLOAT_EQ(probeA->flexStyle().grow, 3.0f);
}

// --- Layout cache ---------------------------------------------------------

TEST(Reconciliation, LayoutSkipsWhenNothingChanged)
{
    WidgetTree tree;
    auto root = std::make_unique<Probe>("root");
    Probe* rootPtr = root.get();
    tree.setRoot(std::move(root));
    tree.mount();

    EXPECT_TRUE(tree.isLayoutDirty());
    tree.layout(Size{100.0f, 100.0f});
    EXPECT_FALSE(tree.isLayoutDirty());
    EXPECT_EQ(rootPtr->measureCalls, 1);

    // Same viewport, clean tree: the result is reused.
    tree.layout(Size{100.0f, 100.0f});
    EXPECT_EQ(rootPtr->measureCalls, 1);

    // Explicit invalidation forces a new pass.
    tree.markLayoutDirty();
    EXPECT_TRUE(tree.isLayoutDirty());
    tree.layout(Size{100.0f, 100.0f});
    EXPECT_EQ(rootPtr->measureCalls, 2);

    // A viewport change invalidates on its own.
    tree.layout(Size{120.0f, 100.0f});
    EXPECT_EQ(rootPtr->measureCalls, 3);
    EXPECT_EQ(tree.viewport(), (Size{120.0f, 100.0f}));
}

TEST(Reconciliation, ReconcileInvalidatesTheLayout)
{
    WidgetTree tree;
    tree.setRoot(std::make_unique<Probe>("root"));
    tree.mount();
    tree.layout(Size{100.0f, 100.0f});
    EXPECT_FALSE(tree.isLayoutDirty());

    tree.reconcile(WidgetSlot{std::make_unique<Probe>("root")});

    EXPECT_TRUE(tree.isLayoutDirty());
    const WidgetId id = tree.root()->id();
    tree.layout(Size{100.0f, 100.0f});
    EXPECT_EQ(tree.root()->id(), id); // still the same instance after relayout
}

// --- Application builder mode ---------------------------------------------

namespace {

std::unique_ptr<Application> makeMockApplication()
{
    Application::setDefaultBackendFactory([] { return std::make_unique<MockBackend>(); });
    return Application::create();
}

} // namespace

TEST(ReconciliationApplication, RebuildsOnlyWhenSomethingChanged)
{
    auto app = makeMockApplication();
    ASSERT_TRUE(app != nullptr);
    MockBackend* backend = MockBackend::last;
    ASSERT_NE(backend, nullptr);

    Property<int> count{0};
    int builds = 0;
    backend->onFrame = [&](int frame) {
        if (frame == 1) {
            count.set(1);
        }
    };

    const HeadlessResult result = app->renderHeadless(
        [&]() -> WidgetSlot {
            ++builds;
            return Column({Text(count.binding().map(
                               [](int value) { return "Count: " + std::to_string(value); })),
                           Text("static")});
        },
        4);

    EXPECT_TRUE(result.ok());
    // one initial build plus exactly one rebuild, idle frames do not rebuild
    EXPECT_EQ(builds, 2);
    EXPECT_GE(backend->repaintRequests, 1);

    Application::setDefaultBackendFactory(nullptr);
}

TEST(ReconciliationApplication, RebuildReusesWidgetInstances)
{
    auto app = makeMockApplication();
    ASSERT_TRUE(app != nullptr);
    MockBackend* backend = MockBackend::last;
    ASSERT_NE(backend, nullptr);

    Tracked::reset();
    Property<int> count{0};
    int unmountsDuringSession = -1;
    backend->onFrame = [&](int frame) {
        if (frame == 2) {
            count.set(5);
        }
        if (frame == 3) {
            // Snapshot before the session tears the tree down.
            unmountsDuringSession = Tracked::unmounts;
        }
    };

    app->renderHeadless(
        [&]() -> WidgetSlot {
            return Column({WidgetPtr{std::make_unique<Tracked>("first")},
                           WidgetPtr{std::make_unique<Tracked>("second")}});
        },
        4);

    // Both children were mounted once, never unmounted during the session, and the
    // rebuild reused the very same instances (same WidgetIds).
    EXPECT_EQ(Tracked::mounts, 2);
    EXPECT_EQ(unmountsDuringSession, 0);
    EXPECT_EQ(Tracked::reused, 2);
    EXPECT_EQ(Tracked::reusedIds, Tracked::mountedIds);
    EXPECT_EQ(count.get(), 5);

    Application::setDefaultBackendFactory(nullptr);
}

TEST(ReconciliationApplication, LegacyRootSessionStillWorks)
{
    auto app = makeMockApplication();
    ASSERT_TRUE(app != nullptr);

    const HeadlessResult result = app->renderHeadless(
        Column({Text("legacy"), Text("session")}), 3);

    EXPECT_TRUE(result.ok());
    EXPECT_EQ(result.frames, 3);

    Application::setDefaultBackendFactory(nullptr);
}
