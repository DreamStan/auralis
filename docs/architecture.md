# Auralis Architecture

Auralis is a headless-first C++20 declarative UI framework. The widget layer never
touches a windowing API: it is a pure `measure → arrange → paint` pipeline on top of
an abstract `Renderer`, so the same widget code runs behind Dear ImGui/BUI, behind a
test double, or inside the benchmark.

## Layers

```text
        +---------------------------------------------------------+
        | Application (window / event loop / frame pipeline)       |  auralis_core
        |   update -> layout -> beginFrame -> paint -> endFrame    |
        +---------------------------+-----------------------------+
                                    | PlatformBackend (abstract)
        +---------------------------v-----------------------------+
        | ImGuiRenderer / ImGuiInput (the only BUI/ImGui code)     |  auralis_backend_imgui
        +---------------------------------------------------------+
                                    | Renderer / InputContext
        +---------------------------------------------------------+
        | Widgets: layout, inputs, containers, overlays, theme     |  auralis_widgets
        |   Card Dialog Popup Stack Scaffold TextField ListView... |
        +---------------------------------------------------------+
                                    | Widget / WidgetTree / reconcile
        +---------------------------------------------------------+
        | Core: WidgetId, WidgetKey, lifecycle, tree, reconcile     |  auralis_core
        +---------------------------------------------------------+
                                    | LayoutEngine / Renderer / Theme / Property
        +-------------------+-------------------+-----------------+
        |  auralis_layout   |  auralis_rendering | auralis_styling |  (headless leaves)
        +-------------------+-------------------+-----------------+
                                    |
                        +-------------------------------+
                        | auralis_reactive (no deps)    |
                        +-------------------------------+
```

## Dependency rules (enforced by the build, not by convention)

| Module | May include / link | Never sees |
|---|---|---|
| `auralis_reactive` | the C++ standard library | every other module |
| `auralis_styling` | `auralis_reactive` types as plain data | widgets, core, rendering, layout |
| `auralis_layout` | the standard library | widgets, rendering, styling, BUI/ImGui |
| `auralis_rendering` | `auralis_layout`, `auralis_styling` | widgets, core, BUI/ImGui |
| `auralis_core` | layout, rendering, reactive | widgets, BUI/ImGui |
| `auralis_widgets` | core, layout, reactive, styling, rendering | BUI/ImGui |
| `auralis_backend_imgui` | everything above **plus** `imgui.h` / BUI | — |

`auralis_tests` links only the headless libraries, so a BUI/ImGui symbol that leaked
into a headless module would fail the link. The one header that lives under
`include/auralis/styling/` but is compiled into `auralis_widgets` is
`ThemeProvider.hpp`: it is a widget wrapper that scopes a theme, kept next to the
tokens it scopes.

## Ownership and lifetimes

- `WidgetPtr` is `std::unique_ptr<Widget>`: the tree owns exactly one instance of
  each widget, and a widget owns its children. No shared ownership in the tree.
- `WidgetSlot` is a single-use, *copyable* handle around a `WidgetPtr` (copying
  moves). It exists so `Column({Text("A"), Button("B")})` works with
  `std::initializer_list`, whose elements are `const`; the slot is consumed by the
  builder that receives it.
- Builders (`Text`, `Card`, …) are one-shot value objects: `.build()` moves the
  configuration and the children into the widget instance. The builder itself can be
  thrown away.
- Reactive state is shared, not owned: `Property<T>` is a small handle on a
  `shared_ptr<PropertyState<T>>`, so a `Binding`, a subscription or a captured lambda
  never dangles when the original `Property` object dies.
- `Subscription` is a move-only RAII handle. Either side may die first; cancelling is
  idempotent and the observed side detaches its slots on destruction. Widgets hold
  their subscriptions as members, so a destroyed widget can never be called back.

## Frame pipeline

```cpp
// Application::frame(viewport)
ReactiveScheduler::flush();     // one repaint per batch, not per assignment
drainPostedTasks();             // thread safe UI task queue
backend.syncInput();            // PlatformBackend -> InputContext
if (rebuildPending_) tree.reconcile(builder());   // declarative session only
tree.update(BuildContext{theme});
tree.layout(viewport);          // skipped while the layout cache is valid
renderer.beginFrame();
tree.paint(RenderContext{renderer, theme, input, deltaTime, requestFrame});
renderer.endFrame();
```

- **Layout cache**: `WidgetTree::layout` returns immediately when neither the tree
  nor the viewport changed (`markLayoutDirty()` invalidates it).
- **Reconciliation**: `WidgetTree::reconcile` matches nodes by concrete type + key,
  reuses the old instance (`updateProps` + `onUpdate`) and keeps its `WidgetId`,
  runtime state and focus; children are matched by key first, then by type+position.
- **Time**: `deltaTime` is the measured frame time (clamped to `[0, 0.05] s`) in a
  window, and a fixed `1/60 s` in headless renders, so screenshots are reproducible.
- **Interaction** happens during `paint`: widgets hit test with
  `InputContext::hitTest`, claim `hot`/`active`/`focused` ids and react to the
  pointer, wheel, key and text events of the current frame. Nothing is polled
  outside a frame.
- **Animations** only *request* another frame (`RenderContext::requestFrame`); they
  never schedule themselves, so an idle UI burns no CPU.

## Rendering abstraction

`Renderer` is the only drawing surface (`drawRect`, `drawText`, `measureText`,
`pushClipRect`/`popClipRect`, `beginFrame`/`endFrame`). Widgets emit fully resolved
rectangles; no renderer performs layout. `BoxStyle` carries the fill, border, corner
radius and elevation; the ImGui backend expands the shadow into a few stacked
translucent rounded rectangles with `ImDrawList` primitives only — no Dear ImGui
widget, no automatic layout.

## Memory model of the reactive + declaration layers

| Layer | Allocation | Freed when |
|---|---|---|
| Property state | one `shared_ptr<PropertyState<T>>` per property | last handle dies |
| Observer list | one entry per subscription | subscription cancels / source dies |
| Widget instance | one `unique_ptr` per node | reconcile drops it, or the tree is destroyed |
| List virtualization | only the visible row window | window moves (unused rows are dropped) |

## Known boundaries

- Single window/ImGui context per process (the backend owns the ImGui context).
- No incremental layout: a dirty tree relayouts from the root (the cache only skips
  completely clean frames).
- Virtualized lists only support fixed row heights.
- Overlays (`Dialog`, `Popup`) draw and hit test inside the space their parent gives
  them; place them in a `Stack` (or at the root) to cover the whole viewport.
