// Phase 3 reactive engine: properties, bindings, computed values, scheduling and
// the widget integration. Headless, no BUI/ImGui.
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "auralis/auralis.hpp"
#include "auralis/reactive/Binding.hpp"
#include "auralis/reactive/Computed.hpp"
#include "auralis/reactive/ObservableValue.hpp"
#include "auralis/reactive/Property.hpp"
#include "auralis/reactive/ReactiveScheduler.hpp"
#include "auralis/reactive/Subscription.hpp"
#include "support/MockRenderer.hpp"

using namespace auralis;
using auralis::test::Harness;

// --- Property: get / set / operator= --------------------------------------

TEST(ReactiveProperty, GetSetAndAssignment)
{
    Property<int> count{0};
    EXPECT_EQ(count.get(), 0);

    count.set(10);
    EXPECT_EQ(count.get(), 10);

    count = 20;
    EXPECT_EQ(count.get(), 20);

    Property<std::string> name{"Auralis"};
    EXPECT_EQ(name.get(), "Auralis");
    name = std::string{"Flex"};
    EXPECT_EQ(name.get(), "Flex");
}

TEST(ReactiveProperty, DefaultConstructedPropertyHasADefaultValue)
{
    Property<int> number;
    EXPECT_EQ(number.get(), 0);
    number.set(3);
    EXPECT_EQ(number.get(), 3);
}

TEST(ReactiveProperty, ChangeNotification)
{
    Property<int> count{0};
    std::vector<int> seen;
    const Subscription subscription = count.subscribe([&](const int& value) { seen.push_back(value); });

    count.set(1);
    count = 2;

    EXPECT_EQ(seen, (std::vector<int>{1, 2}));
}

TEST(ReactiveProperty, SameValueDoesNotNotify)
{
    Property<int> count{5};
    int calls = 0;
    const Subscription subscription = count.subscribe([&](const int&) { ++calls; });

    count.set(5);
    count = 5;
    EXPECT_EQ(calls, 0);

    count.set(6);
    EXPECT_EQ(calls, 1);
}

TEST(ReactiveProperty, MultipleSubscribersAllRun)
{
    Property<int> count{0};
    int first = 0;
    int second = 0;
    int third = 0;
    ScopedSubscriptions subscriptions;
    subscriptions.add(count.subscribe([&](const int&) { ++first; }));
    subscriptions.add(count.subscribe([&](const int&) { ++second; }));
    subscriptions.add(count.subscribe([&](const int&) { ++third; }));

    count.set(1);

    EXPECT_EQ(first, 1);
    EXPECT_EQ(second, 1);
    EXPECT_EQ(third, 1);
    EXPECT_EQ(subscriptions.size(), 3u);
}

TEST(ReactiveProperty, SubscribersMayCancelWhileBeingNotified)
{
    Property<int> count{0};
    int firstCalls = 0;
    int secondCalls = 0;
    Subscription first;
    first = count.subscribe([&](const int&) {
        ++firstCalls;
        first.cancel(); // self cancellation inside the callback
    });
    const Subscription second = count.subscribe([&](const int&) { ++secondCalls; });

    count.set(1);
    EXPECT_EQ(firstCalls, 1);
    EXPECT_EQ(secondCalls, 1);

    count.set(2);
    EXPECT_EQ(firstCalls, 1);
    EXPECT_EQ(secondCalls, 2);
}

TEST(ReactiveProperty, SubscribersMaySubscribeWhileBeingNotified)
{
    Property<int> count{0};
    int lateCalls = 0;
    Subscription late;
    const Subscription first = count.subscribe([&](const int&) {
        if (!late.active()) {
            late = count.subscribe([&](const int&) { ++lateCalls; });
        }
    });

    count.set(1);
    EXPECT_EQ(lateCalls, 0); // not part of the snapshot that is running

    count.set(2);
    EXPECT_EQ(lateCalls, 1);
}

// --- Binding: map, chained map --------------------------------------------

TEST(ReactiveBinding, MapDerivesAValue)
{
    Property<int> count{2};
    const Binding<int> base = count.binding();
    const auto doubled = base.map([](int value) { return value * 2; });

    EXPECT_EQ(doubled.get(), 4);
    count.set(5);
    EXPECT_EQ(doubled.get(), 10);
}

TEST(ReactiveBinding, ChainedMapPropagatesUpstreamChanges)
{
    Property<int> count{2};
    const auto label = count.binding()
                           .map([](int value) { return "Count: " + std::to_string(value); })
                           .map([](const std::string& text) { return text + "!"; });

    EXPECT_EQ(label.get(), "Count: 2!");

    int calls = 0;
    std::string last;
    const Subscription subscription = label.subscribe([&](const std::string& value) {
        ++calls;
        last = value;
    });

    count.set(7);
    EXPECT_EQ(calls, 1);
    EXPECT_EQ(last, "Count: 7!");
    EXPECT_EQ(label.get(), "Count: 7!");
}

TEST(ReactiveBinding, MappedValueSkipsUnchangedResults)
{
    Property<int> count{2};
    const auto parity = count.binding().map([](int value) { return value % 2; });
    int calls = 0;
    const Subscription subscription = parity.subscribe([&](const int&) { ++calls; });

    count.set(4); // 4 % 2 == 2 % 2
    EXPECT_EQ(calls, 0);

    count.set(5);
    EXPECT_EQ(calls, 1);
}

TEST(ReactiveBinding, MappedBindingMayDieBeforeItsSubscription)
{
    Subscription subscription;
    int last = 0;
    {
        Property<int> value{1};
        {
            const auto mapped = value.binding().map([](int number) { return number * 10; });
            subscription = mapped.subscribe([&](const int& number) { last = number; });
        } // the mapped binding and its adapter are gone
        value.set(3);
        EXPECT_EQ(last, 30);
    }
    subscription.cancel();
}

// --- Computed: dependencies, laziness, invalidation -----------------------

TEST(ReactiveComputed, DependenciesAndLazyEvaluation)
{
    Property<double> price{100.0};
    Property<int> quantity{2};
    int computations = 0;

    const auto total = Computed<double>::create(
        [&] {
            ++computations;
            return price.get() * static_cast<double>(quantity.get());
        },
        {price.observable(), quantity.observable()});

    EXPECT_EQ(total->get(), 200.0);
    EXPECT_EQ(computations, 1);
    EXPECT_FALSE(total->isDirty());

    EXPECT_EQ(total->get(), 200.0);
    EXPECT_EQ(computations, 1); // cached
}

TEST(ReactiveComputed, DependencyInvalidationIsLazy)
{
    Property<int> base{1};
    int computations = 0;
    const auto doubled = Computed<int>::create(
        [&] {
            ++computations;
            return base.get() * 2;
        },
        {base.observable()});

    EXPECT_EQ(doubled->get(), 2);

    base.set(4);
    EXPECT_TRUE(doubled->isDirty());
    EXPECT_EQ(computations, 1); // nothing recomputed yet

    EXPECT_EQ(doubled->get(), 8);
    EXPECT_EQ(computations, 2);
    EXPECT_FALSE(doubled->isDirty());
}

TEST(ReactiveComputed, NotifiesSubscribersOnlyWhenTheValueChanges)
{
    Property<int> base{1};
    const auto parity = Computed<std::string>::create(
        [&] { return base.get() % 2 == 0 ? std::string{"even"} : std::string{"odd"}; },
        {base.observable()});

    int calls = 0;
    std::string last;
    const Subscription subscription = parity->subscribe([&](const std::string& value) {
        ++calls;
        last = value;
    });

    base.set(3); // still odd
    EXPECT_EQ(calls, 0);

    base.set(4);
    EXPECT_EQ(calls, 1);
    EXPECT_EQ(last, "even");
}

TEST(ReactiveComputed, ChainedComputedValuesInvalidate)
{
    Property<int> base{1};
    const auto doubled = Computed<int>::create([&] { return base.get() * 2; }, {base.observable()});
    const auto quadrupled =
        Computed<int>::create([&]
        {
            fprintf(stderr, "doubled: %d\n", doubled->get());
            return doubled->get() * 2;
        }, {doubled->observable()});

    EXPECT_EQ(quadrupled->get(), 4);

    base.set(3);
    EXPECT_TRUE(doubled->isDirty());
    EXPECT_TRUE(quadrupled->isDirty());
    EXPECT_EQ(quadrupled->get(), 12);
    EXPECT_FALSE(quadrupled->isDirty());
}

TEST(ReactiveComputed, ComputedOverAMappedBinding)
{
    Property<int> base{2};
    const Binding<int> doubled = base.binding().map([](int value) { return value * 2; });
    const auto quadrupled = Computed<int>::create([&] { return doubled.get() * 2; }, {doubled.observable()});

    EXPECT_EQ(quadrupled->get(), 8);
    base.set(5);
    EXPECT_TRUE(quadrupled->isDirty());
    EXPECT_EQ(quadrupled->get(), 20);
}

// --- Bidirectional binding ------------------------------------------------

TEST(ReactiveBidirectional, SyncsBothDirections)
{
    Property<std::string> first{"a"};
    Property<std::string> second{"b"};

    const Subscription link = first.bindBidirectional(second);

    EXPECT_EQ(second.get(), "a"); // the current value is pushed on bind

    first.set("x");
    EXPECT_EQ(second.get(), "x");

    second.set("y");
    EXPECT_EQ(first.get(), "y");
}

TEST(ReactiveBidirectional, DoesNotNotifyItselfIntoALoop)
{
    Property<int> a{0};
    Property<int> b{0};
    int aCalls = 0;
    int bCalls = 0;
    const Subscription aSub = a.subscribe([&](const int&) { ++aCalls; });
    const Subscription bSub = b.subscribe([&](const int&) { ++bCalls; });

    const Subscription link = a.bindBidirectional(b);
    a.set(5);

    EXPECT_EQ(b.get(), 5);
    EXPECT_EQ(aCalls, 1);
    EXPECT_EQ(bCalls, 1);

    b.set(9);
    EXPECT_EQ(a.get(), 9);
    EXPECT_EQ(aCalls, 2);
    EXPECT_EQ(bCalls, 2);
}

TEST(ReactiveBidirectional, UnbindLeavesBothIndependent)
{
    Property<int> a{1};
    Property<int> b{1};
    Subscription link = a.bindBidirectional(b);

    link.cancel();

    a.set(10);
    EXPECT_EQ(b.get(), 1);

    b.set(20);
    EXPECT_EQ(a.get(), 10);
}

TEST(ReactiveBidirectional, SurvivesOneSideDestruction)
{
    auto a = std::make_unique<Property<int>>(1);
    Property<int> b{2};

    const Subscription link = a->bindBidirectional(b);
    EXPECT_EQ(b.get(), 1);

    a.reset(); // the observed side is gone

    b.set(5); // must not crash and must not reach a dead target
    EXPECT_EQ(b.get(), 5);
}

TEST(ReactiveBidirectional, SelfBindingIsANoOp)
{
    Property<int> value{3};
    int calls = 0;
    const Subscription subscription = value.subscribe([&](const int&) { ++calls; });

    const Subscription link = value.bindBidirectional(value);

    value.set(4);
    EXPECT_EQ(value.get(), 4);
    EXPECT_EQ(calls, 1);
}

// --- Subscription cancellation --------------------------------------------

TEST(ReactiveSubscription, ExplicitCancelStopsCallbacks)
{
    Property<int> value{0};
    int calls = 0;
    Subscription subscription = value.subscribe([&](const int&) { ++calls; });

    value.set(1);
    EXPECT_EQ(calls, 1);
    EXPECT_TRUE(subscription.active());

    subscription.cancel();
    EXPECT_FALSE(subscription.active());

    value.set(2);
    EXPECT_EQ(calls, 1);

    subscription.cancel(); // idempotent
    EXPECT_EQ(calls, 1);
}

TEST(ReactiveSubscription, RaiiScopeStopsCallbacks)
{
    Property<int> value{0};
    int calls = 0;
    {
        const Subscription subscription = value.subscribe([&](const int&) { ++calls; });
        value.set(1);
        EXPECT_EQ(calls, 1);
    }
    value.set(2);
    EXPECT_EQ(calls, 1);
}

TEST(ReactiveSubscription, CombineCancelsEveryPart)
{
    Property<int> a{0};
    Property<int> b{0};
    int calls = 0;
    Subscription both = Subscription::combine(a.subscribe([&](const int&) { ++calls; }),
                                              b.subscribe([&](const int&) { ++calls; }));

    a.set(1);
    b.set(1);
    EXPECT_EQ(calls, 2);

    both.cancel();
    a.set(2);
    b.set(2);
    EXPECT_EQ(calls, 2);
}

// --- Observer lifetime ----------------------------------------------------

TEST(ReactiveLifetime, SourceDestroyedBeforeSubscription)
{
    Subscription subscription;
    {
        Property<int> value{1};
        subscription = value.binding().subscribe([](const int&) {});
        EXPECT_TRUE(subscription.active());
    }
    EXPECT_FALSE(subscription.active());
    subscription.cancel(); // safe, nothing to remove
}

TEST(ReactiveLifetime, ObserverDestroyedBeforeSource)
{
    Property<int> value{0};
    int calls = 0;
    {
        const Subscription subscription = value.subscribe([&](const int&) { ++calls; });
        value.set(1);
        EXPECT_EQ(calls, 1);
    }
    value.set(2);
    EXPECT_EQ(calls, 1);
}

TEST(ReactiveLifetime, BindingOutlivesTheProperty)
{
    Binding<int> binding;
    {
        Property<int> value{3};
        binding = value.binding();
    }

    EXPECT_TRUE(binding.valid());
    EXPECT_EQ(binding.get(), 3);

    int calls = 0;
    Subscription subscription = binding.subscribe([&](const int&) { ++calls; });
    EXPECT_EQ(calls, 0);
    subscription.cancel();
}

TEST(ReactiveLifetime, PropertyCopiesShareTheSameState)
{
    Property<int> first{1};
    Property<int> second = first;

    int calls = 0;
    const Subscription subscription = first.subscribe([&](const int&) { ++calls; });

    second.set(2);
    EXPECT_EQ(first.get(), 2);
    EXPECT_EQ(calls, 1);
}

// --- Scheduler ------------------------------------------------------------

TEST(ReactiveScheduler, MarkDirtyDispatchesOnce)
{
    ReactiveScheduler scheduler;
    int calls = 0;
    scheduler.setOnDirty([&] { ++calls; });

    scheduler.markDirty();
    EXPECT_EQ(calls, 1);
    EXPECT_FALSE(scheduler.isDirty());

    scheduler.flush(); // nothing pending
    EXPECT_EQ(calls, 1);
}

TEST(ReactiveScheduler, BatchDefersToOneDispatch)
{
    ReactiveScheduler scheduler;
    int calls = 0;
    scheduler.setOnDirty([&] { ++calls; });

    scheduler.batch([&] {
        scheduler.markDirty();
        scheduler.schedule();
        EXPECT_EQ(calls, 0); // deferred while the batch runs
    });

    EXPECT_EQ(calls, 1);
    EXPECT_FALSE(scheduler.isDirty());
}

TEST(ReactiveScheduler, NoHookIsHarmless)
{
    ReactiveScheduler scheduler;
    scheduler.markDirty(); // nobody listens: nothing to call, no crash
    EXPECT_FALSE(scheduler.isDirty());

    int calls = 0;
    scheduler.setOnDirty([&] { ++calls; });
    scheduler.markDirty();
    EXPECT_EQ(calls, 1);
}

TEST(ReactiveScheduler, FlushDrainsAPendingSignalInsideABatch)
{
    ReactiveScheduler scheduler;
    int calls = 0;
    scheduler.setOnDirty([&] { ++calls; });

    scheduler.batch([&] {
        scheduler.markDirty();
        scheduler.flush(); // explicit drain
        EXPECT_EQ(calls, 1);
    });

    EXPECT_EQ(calls, 1); // the end of the batch does not dispatch twice
}

TEST(ReactiveScheduler, NestedBatchesDispatchOnce)
{
    ReactiveScheduler scheduler;
    int calls = 0;
    scheduler.setOnDirty([&] { ++calls; });

    scheduler.batch([&] {
        scheduler.batch([&] { scheduler.markDirty(); });
        scheduler.markDirty();
    });

    EXPECT_EQ(calls, 1);
}

// --- Widget integration ---------------------------------------------------

TEST(ReactiveWidgets, TextFollowsABinding)
{
    Property<int> count{0};
    Harness harness(Text(count.binding().map([](int value) {
                              return "Count: " + std::to_string(value);
                          }))
                        .fontSize(16));

    harness.frame(Size{300.0f, 120.0f});
    ASSERT_FALSE(harness.renderer.texts.empty());
    EXPECT_EQ(harness.renderer.texts.back().text, "Count: 0");

    count.set(7);
    harness.frame(Size{300.0f, 120.0f});
    EXPECT_EQ(harness.renderer.texts.back().text, "Count: 7");
}

TEST(ReactiveWidgets, PropertyChangeRequestsARepaintThroughTheScheduler)
{
    Property<int> count{0};
    Harness harness(Text(count.binding().map([](int value) { return std::to_string(value); })));

    int repaintRequests = 0;
    ReactiveScheduler::shared().setOnDirty([&] { ++repaintRequests; });

    count.set(1);
    EXPECT_EQ(repaintRequests, 1);

    count.set(4);
    EXPECT_EQ(repaintRequests, 2);

    ReactiveScheduler::shared().setOnDirty(nullptr);
}

TEST(ReactiveWidgets, DestroyedWidgetStopsReceivingUpdates)
{
    Property<int> count{1};
    int mapCalls = 0;

    {
        Harness harness(Text(count.binding().map([&](int value) {
                                  ++mapCalls;
                                  return std::to_string(value);
                              })));
        harness.frame(Size{200.0f, 60.0f});
        count.set(2);
        harness.frame(Size{200.0f, 60.0f});
        EXPECT_GT(mapCalls, 1);
    } // the widget and its subscription are gone

    const int callsAfterDestroy = mapCalls;
    count.set(3);
    count.set(4);
    EXPECT_EQ(mapCalls, callsAfterDestroy);
}

TEST(ReactiveWidgets, ComputedCanDriveText)
{
    Property<double> price{100.0};
    Property<int> quantity{2};
    const auto total = Computed<std::string>::create(
        [&] {
            return "Total: " + std::to_string(static_cast<int>(price.get() * quantity.get()));
        },
        {price.observable(), quantity.observable()});

    Harness harness(Text(total->binding()).fontSize(14));

    harness.frame(Size{300.0f, 80.0f});
    ASSERT_FALSE(harness.renderer.texts.empty());
    EXPECT_EQ(harness.renderer.texts.back().text, "Total: 200");

    quantity.set(3);
    harness.frame(Size{300.0f, 80.0f});
    EXPECT_EQ(harness.renderer.texts.back().text, "Total: 300");
}
