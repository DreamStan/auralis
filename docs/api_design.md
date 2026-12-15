# Auralis API Design

Everything is in `namespace auralis`; `#include "auralis/auralis.hpp"` pulls in the
whole headless framework plus the ImGui backend registration. Widget builders are
single-use values: configure them with chainable calls and hand them to a parent (or
to `Application`), which converts them through `WidgetBuilder::operator WidgetSlot()`.

## 1. Declarative widgets

```cpp
Column({
    Text("Inbox").fontSize(22).bold(),
    Text("3 unread").fontSize(12).color(Color("#888888")),
    Row({Button("Archive"), Spacer(), Button("Delete")}).spacing(8),
})
    .spacing(12)
    .padding(20)
    .align(AlignItems::Stretch);
```

| Widget | Shape |
|---|---|
| `Text(std::string)` / `Text(Binding<std::string>)` | `.fontSize .bold .weight .color .align` |
| `Button(std::string)` | `.onClick .onHover .enabled` |
| `Row` / `Column` | `.spacing .padding .align .justify .wrap` |
| `Expanded(child, flex)` / `Spacer(flex)` | grow into the free main-axis space |
| `Padding(child, insets)` / `Center(child)` / `SizedBox(w, h, child)` | plain boxes |
| `Container(child)` | `.padding .background .borderRadius .border .width .height` |
| `Stack({...})` / `Positioned(child, x, y)` | overlay: declaration order paints last-on-top |
| `Card(child)` or `Card({...})` | themed surface, round corners, shadow, inner column |
| `Scaffold().appBar(AppBar(title))` | fixed height bar (`.actions .height`) + body filling the rest |
| `ScrollView(child)` | wheel scrolling, clipping, scrollbar, `.scrollSpeed` |
| `ListView(count, rowHeight, builder)` | virtualized rows, only the visible window is built |
| `TextField` `Checkbox` `RadioButton` `Slider` `ComboBox` | form inputs, see below |
| `Dialog(title, content)` / `Popup(child)` | overlays that dismiss on Escape / outside click |
| `ThemeProvider(theme, child)` | scopes a theme (static, `Property<Theme>` or `Binding<Theme>`) |

A single-child `Card`/`Container`/`Padding` takes the child directly
(`Card(textWidget)`); the braced form is for two or more children
(`Card({Text("A"), Text("B")})`) — with exactly one braced element the compiler
cannot tell the two constructors apart, so use the unbraced form there.

## 2. Builder and WidgetSlot pattern

```cpp
class Card : public WidgetBuilder<Card> {      // every builder derives from this
public:
    Card& padding(EdgeInsets padding);         // configure: returns *this
    WidgetPtr build();                         // build: moves the configuration out
};

class WidgetSlot {                             // single-use owning handle
    WidgetPtr take();
};
```

- `operator WidgetSlot()` is what makes `Column({Text("a"), Button("b")})` work with
  `std::initializer_list`, whose elements are `const`: copying a slot moves the
  pointer out of it.
- `WidgetBuilder` also collects the flex item overrides (`.flexGrow`,
  `.flexShrink`, `.flexBasis`, `.flexStyle`, `.margin`, `.alignSelf`) and applies
  them in `build()`, so a widget that already sets its own flex style keeps it
  unless the caller overrides it.
- Every widget is a `Widget` subclass with `measure`, `arrange`, `paint` and
  `updateProps`. Builders are never stored in the tree; only widgets are.
- `.key(WidgetKey)` gives a node an explicit identity, which is what lets keyed
  lists reorder/insert/remove without losing state.

## 3. Reactive state

```cpp
Property<int> counter{0};
Property<std::string> name{"Auralis User"};

auto summary = Computed<std::string>::create(
    [&] { return name.get() + " / " + std::to_string(counter.get()); },
    {name.observable(), counter.observable()});

Text(counter.binding().map([](int v) { return "Count: " + std::to_string(v); }));
Text(Binding<std::string>{summary});
TextField().bind(name);                       // two way: typing writes the property
```

- `Property<T>` — cheap copyable handle on shared state; `set()` suppresses equal
  values, notifies observers once and marks the UI dirty (batched).
- `Binding<T>` — read-only view with chained `.map(f)`.
- `Computed<T>` — explicit dependencies, lazy recompute, notifies only on change.
- `Subscription` — move-only RAII; either side may die first.
- Writes must happen on the UI thread; other threads use `Application::post`.
- A property change requests a repaint; in a builder session
  (`app->run(builder)`) it also rebuilds and reconciles, so idle frames do nothing.

## 4. Styling and themes

```cpp
struct Typography { float display, title, heading, body, caption; };

struct Theme {
    Color primary, primaryHover, primaryPressed, onPrimary, secondary;
    Color background, surface, surfaceVariant;
    Color text, textSecondary, border, shadow;
    Typography typography;
    float borderRadius, spacing, elevation;
};

Theme::light();  Theme::dark();                     // framework defaults
Theme::materialLight();  Theme::materialDark();     // Material 3 inspired
Theme::fluentLight();    Theme::fluentDark();       // Fluent inspired
```

- Widgets read tokens from `RenderContext::theme()`; nothing hard codes a color.
  `Text` follows `theme.text` unless `.color()` was called explicitly.
- `BoxStyle` carries `background`, `borderColor`, `borderWidth`, `borderRadius`,
  `elevation` and `shadowColor`. A card uses `theme.elevation`; overlays stack
  higher. The backend paints the shadow as a few stacked translucent rounded
  rectangles.
- `Color::lerp(a, b, t)` is the interpolation primitive used by the transitions.

### Scoping and switching themes

```cpp
Property<Theme> theme{Theme::light()};

auto page = ThemeProvider(theme,        // everything below paints with `theme`
                          Container(Scaffold()...).background(theme.get().background));
```

A nested `ThemeProvider` overrides its subtree only, and setting the property switches
the theme at runtime (the builder re-runs and the provider repaints its subtree).

### Transitions

`RenderContext::deltaTime()` is the frame length. `Button` interpolates
`hoverProgress`/`pressProgress` towards their target with one linear step per frame
(`0.12 s` full transition) between `primary`, `primaryHover` and `primaryPressed`,
and calls `RenderContext::requestFrame()` while a transition is running — so the
loop stops as soon as everything settled. There is no animation engine, no timeline
and no per-frame allocation.

## 5. Input

`InputContext` (owned by the backend, one frame of state) exposes pointer
position/down/pressed/released, wheel deltas, key edges, UTF-8 text input, and the
shared `hot`/`active`/`focused` ids. Widgets handle interaction inside `paint`:

```cpp
if (input.hitTest(bounds()) && input.pointerPressed()) { input.setActive(id().value()); }
if (input.pointerReleased() && input.active() == id().value()) { /* click */ }
if (input.isFocused(id().value())) { /* key + text input */ }
```

`TextField` supports focus/blur, UTF-8 aware caret movement and Backspace,
Left/Right/Home/End, Enter submit, and paints its own caret.

## 6. Application

```cpp
std::unique_ptr<Application> app = Application::create();   // nullptr without a backend
app->setTitle("Auralis").setSize(1280, 800).setTheme(Theme::light());

app->run(page);                                   // native window, blocking
app->run(builder);                                // declarative session (reconciles)
app->renderHeadless(page, 4);                     // offscreen, returns HeadlessResult
app->renderToPng(builder, "out.png", 4);          // offscreen + PNG
app->post([]{ /* UI thread task */ });
app->requestFrame();
```

Frame pipeline: `flush reactive → posted tasks → sync input → reconcile (if needed)
→ update → layout (cached) → paint`. `deltaTime()` is the measured frame time,
clamped, and a fixed `1/60 s` for headless renders.

## 7. Examples map

| Example | Shows |
|---|---|
| `hello_world` | the smallest tree |
| `counter` | `Property` + `Text(binding)` |
| `flex_layout` | grow, wrap, shrink, margins |
| `reactive_binding` | `map`, `Computed`, bidirectional properties |
| `dynamic_ui` | reconciliation: conditional widgets, keyed list reorder |
| `components` | every Phase 5 component |
| `dashboard` | the Phase 6 acceptance dashboard (`--theme`, `--size`) |
| `benchmark` | headless build/layout/paint/reactive/memory numbers |

All examples accept `--screenshot <path>` (headless render + PNG, then exit) and
`--size WxH`; `dashboard` additionally takes
`--theme light|dark|material-light|material-dark|fluent-light|fluent-dark`.
