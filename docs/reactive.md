# Auralis Reactive: Property, Binding, Computed

`auralis_reactive` is a standalone module: its headers include nothing but the C++
standard library, and it never sees widgets, layout, rendering or BUI/ImGui. The
widget layers depend on it, not the other way around.

| File | Content |
|---|---|
| `include/auralis/reactive/Subscription.hpp` | move-only RAII handle, `SubscriptionList` |
| `include/auralis/reactive/ObservableValue.hpp` | value-less `Observable`, typed `ObservableValue<T>` |
| `include/auralis/reactive/detail/ObserverRegistry.hpp` | shared observer list (value and invalidation flavours) |
| `include/auralis/reactive/Property.hpp` | read/write `Property<T>`, shared state, bidirectional binding |
| `include/auralis/reactive/Binding.hpp` | read-only `Binding<T>` with `map` |
| `include/auralis/reactive/Computed.hpp` | derived value with explicit dependencies, lazy recompute |
| `include/auralis/reactive/ReactiveScheduler.hpp` | dirty flag batching + repaint hook |

## Subscription

```cpp
Subscription subscription = value.subscribe([](const int& v) { /* ... */ });
subscription.cancel();     // or just let it go out of scope
if (!subscription.active()) { /* cancelled, or the source died */ }
```

A `Subscription` is move-only and owns a shared *cancellation slot*. Either side
can disappear first:

- the observer cancels (explicitly or by destroying the handle): the slot runs
  its removal action once, then forgets it;
- the observed source is destroyed: the source detaches every slot it handed out,
  so a later `cancel()` is a no-op and never touches freed memory.

`SubscriptionList` (alias `ScopedSubscriptions`) keeps several of them together
and cancels all of them on `clear()` or destruction. `Subscription::combine(a, b)`
and the `std::vector` overload fuse several handles into one (used by the
bidirectional link).

## Property

```cpp
Property<int> count{0};

count.get();          // 0
count.set(10);        // notifies once
count = 20;           // same as set()

Subscription sub = count.subscribe([](const int& value) { /* ... */ });
Binding<int> binding = count.binding();
std::shared_ptr<ObservableValue<int>> observable = count.observable();
```

Semantics:

- **Shared state.** `Property` handles are copyable and all point at one
  `PropertyState<T>` (value + observer registry). A `Binding`, an adapter or a
  subscription therefore never holds a dangling reference to a destroyed
  `Property` object; a binding created from a property keeps working (returning
  the last value) after every `Property` handle is gone.
- **Same value, no notification.** When `T` supports `==` an unchanged assignment
  returns immediately without touching the observers.
- **Several observers.** They are notified in registration order, each with the
  new value. Because notification iterates over a snapshot of the callbacks, a
  listener may subscribe or cancel (even itself) while being notified.
- **No mutex.** Properties are UI thread values. Background
  threads must hand work to the UI thread, for example through `Application::post`.

### Bidirectional binding

```cpp
Property<std::string> first{"a"};
Property<std::string> second{"b"};

Subscription link = first.bindBidirectional(second);   // second becomes "a"
first.set("x");    // second == "x"
second.set("y");   // first  == "y"
link.cancel();     // both independent again
```

`bindBidirectional` pushes the current value to the other side immediately, then
keeps both in sync. A shared reentrancy guard (plus same-value suppression) makes
the mirrored echo stop after one hop, so no infinite notification loop. Either
property may be destroyed first: the surviving side keeps working, the dead
direction turns into a no-op (`weak_ptr` to the peer state), and cancelling the
returned subscription unbinds both directions.

## Binding

A `Binding<T>` is a read-only handle on an `ObservableValue<T>` with value
semantics; `get()` reads the current value, `subscribe()` follows changes.

```cpp
Binding<std::string> label = count.binding()
    .map([](int v) { return "Count: " + std::to_string(v); })
    .map([](const std::string& s) { return s + "!"; });

label.get();                 // "Count: 20!"
```

`map` builds a `MappedObservable` adapter that holds its upstream binding and a
map functor. Its subscription callback captures the functor and the listener, not
the adapter, so the adapter may die while an upstream subscription is still
alive. A mapped value that is unchanged is not reported (when `U` supports `==`).

## Computed

```cpp
Property<double> price{100.0};
Property<int> quantity{2};

auto total = Computed<double>::create(
    [&] { return price.get() * quantity.get(); },
    {price.observable(), quantity.observable()});

total->isDirty();   // true until first read
total->get();       // 200, cached
price.set(150.0);
total->isDirty();   // true again, nothing recomputed yet
total->get();       // 300, recomputed once
```

Dependencies are explicit (`initializer_list` or `std::vector` of
`std::shared_ptr<Observable>`); there is no implicit read tracking. On
invalidation the computed value only sets `dirty_` and notifies its
*invalidation* listeners (this is how one `Computed` depends on another, keeping
whole chains lazy). With at least one value subscriber the value is recomputed
right away so the subscriber can be notified, but only when the result really
changed. `binding()` and `observable()` expose the computed value like any other
observable; `create()` hands out a `std::shared_ptr` because those accessors need
shared ownership.

## ReactiveScheduler

```cpp
ReactiveScheduler scheduler;
scheduler.setOnDirty([]{ /* request a repaint */ });

scheduler.markDirty();                    // dispatched immediately
scheduler.batch([]{                       // one dispatch for the whole batch
    scheduler.markDirty();
    scheduler.markDirty();
});
scheduler.flush();                        // drains a pending signal
```

The process wide instance (`ReactiveScheduler::shared()`) is what bound widgets
report to. `Application` wires it up for the duration of a session: the dirty
callback calls `requestFrame()`, and every frame starts with
`ReactiveScheduler::shared().flush()`.

## Widget integration

```cpp
Property<int> count{0};

Column({
    Text("Counter").fontSize(24).bold(),
    Text(count.binding().map([](int v) { return "Count: " + std::to_string(v); })),
    Button("Increment").onClick([&count] { count = count.get() + 1; }),
});
```

`Text` accepts a `Binding<std::string>`. The text widget keeps the subscription
for its own lifetime: the callback updates a cached string and marks the
scheduler dirty, so the next frame repaints with the new text. A destroyed widget
cancels its subscription, therefore a property update after the widget tree is
gone never calls into dead memory.

Because a change only schedules a repaint, several property updates in one frame
collapse into a single `requestFrame()` (and into one `flush` per frame).

## Tests

`tests/reactive/ReactiveTest.cpp` covers the reactive test matrix:
property get/set/assignment, change and same-value notification, multiple
subscribers (including subscribing and cancelling from inside a callback), binding
`map` and chained maps, computed dependencies with lazy recompute and dependency
invalidation, bidirectional binding (sync, no loop, unbind, one side destroyed),
subscription cancellation (explicit and RAII), observer lifetime in both
directions, scheduler batching/flushing, and the widget integration (bound text
follows the property, destroyed widgets stop receiving updates).
