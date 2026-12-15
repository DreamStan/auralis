# Auralis

> **Auralis — A Declarative UI Framework for Modern C++.**

*Build beautiful interfaces. Compose naturally. React intelligently.*

Auralis is a lightweight, modular **C++20** UI framework that brings Flutter-style declarative widget composition, CSS Flexbox layout, and JavaFX-style reactive bindings to native C++—without exposing or coupling your application code to `ImGui::Begin` / `SameLine` / `BUI` internals.

---

## Screenshots

| Dashboard (Light Theme) | Dashboard (Material Dark Theme) |
|---|---|
| ![Auralis Dashboard — Light Theme](docs/images/dashboard_light.png) | ![Auralis Dashboard — Material Dark Theme](docs/images/dashboard_dark.png) |

| Modern Components (`examples/components`) | Flexbox Layout (`examples/flex_layout`) |
|---|---|
| ![Auralis Components Showcase](docs/images/components.png) | ![Auralis Flexbox Layout](docs/images/flex_layout.png) |

---

## Features

- [x] **Declarative Widget Composition**: Fluent value-like builders (`Column`, `Row`, `Center`, `Padding`, `Container`, `Card`, `Scaffold`, ...) backed by strict `std::unique_ptr<Widget>` ownership via single-use `WidgetSlot`.
- [x] **Standalone Flexbox Layout Engine**: Pure-math two-phase (`measure` / `arrange`) Flexbox supporting `Row` / `Column`, `flexGrow`, weighted `flexShrink` (`baseSize * shrink`) with min/max freeze-and-redistribute, `flexBasis` (`auto` / `px` / `%`), `FlexWrap` (`NoWrap` / `Wrap` / `WrapReverse`), `JustifyContent` (all 6 modes), `AlignItems` & `AlignSelf` (including `Baseline`), `gap`, `padding`, four-sided `margin`, nested containers, and overflow safety.
- [x] **Reactive State Engine**: Lock-free, UI-thread `Property<T>`, read-only `Binding<T>` with chained `.map(...)`, lazy explicit-dependency `Computed<T>`, reentrancy-safe `bindBidirectional`, RAII `Subscription`, and batched `ReactiveScheduler`.
- [x] **Tree Reconciliation & Lifecycle**: Stable `WidgetId` + explicit `WidgetKey` sibling matching (with duplicate-key validation), runtime state preservation across rebuilds, `onMount` / `onUpdate` / `onUnmount` hooks, dirty layout caching, and builder-driven `Application::run(builder)`.
- [x] **Core & Layout Widgets**: `Text` (static, provider, `Binding<std::string>`), `Button` (animated hover/press transitions), `Row`, `Column`, `Expanded`, `Spacer`, `Padding`, `Center`, `SizedBox`, `Container`, `Stack`, `Positioned`, `Card`, `Scaffold`, `AppBar`.
- [x] **Interactive Form & Scroll Components**: `TextField` (UTF-8, caret movement, submit, two-way `Property` binding), `Checkbox`, `RadioButton` (with radio-group binding), `Slider`, `ComboBox`, `ScrollView` (clip rects + scrollbar), fixed-height virtualized `ListView`, `Dialog`, `Popup`.
- [x] **Theming & Elevation**: Design tokens (colors, typography scale, border radius, spacing, elevation), layered rounded drop shadows, 6 built-in presets (`light`, `dark`, `materialLight`, `materialDark`, `fluentLight`, `fluentDark`), and runtime `ThemeProvider`.
- [x] **Backend Isolation & Headless CI**: Strict CMake-enforced separation between headless libraries (`auralis_headless`) and the BUI/ImGui backend (`auralis_backend_imgui`), plus offscreen rendering & PNG export (`renderHeadless` / `renderToPng`) and 241 passing GoogleTest tests.
- [ ] **`Image` widget & renderer texture abstraction** (`Renderer::drawImage`, image loading/caching in backend).
- [ ] **`Button` focus lifecycle & keyboard activation** (`onFocus` / `onBlur`, Enter/Space activation).
- [ ] **Global keyboard Tab focus traversal** across interactive controls.
- [ ] **`TextField` text selection, clipboard copy/paste, and undo/redo**.
- [ ] **Multi-line `Text` wrapping & ellipsis truncation**.
- [ ] **Variable-height virtualized `ListView`** (sections & sticky headers).
- [ ] **Nested `ScrollView` wheel-event consumption** (preventing simultaneous inner + outer scrolling).
- [ ] **Global Overlay / Portal layer & modal focus trap** for `Dialog` and `Popup`.
- [ ] **Application-level `Page`, `ViewModel`, and `Navigation` stack**.
- [ ] **`DrawCommand` buffered/sorted rendering pipeline**.
- [ ] **Incremental subtree layout & dirty-rectangle partial repaint**.
- [ ] **Automatic runtime dependency tracking** for `Computed<T>`.
- [ ] **General property animation & timeline system** (beyond `Button` hover/press).
- [ ] **Drag & Drop input abstraction**.
- [ ] **Multi-window / multi-`Application` support** per process.
- [ ] **Windows (MSVC), Linux (GCC/Clang), and Release CI verification**.

---

## Quick Start

```cpp
#include "auralis/auralis.hpp"

using namespace auralis;

int main()
{
    Property<int> counter{0};

    auto app = Application::create();
    app->setTitle("Auralis Counter").setSize(720, 480);

    return app->run([&]() -> WidgetSlot {
        return Scaffold()
            .appBar(AppBar("Auralis"))
            .body(Center(
                Card({
                    Text("Welcome to Auralis").fontSize(24).bold(),
                    Text(counter.binding().map([](int value) {
                        return "Count: " + std::to_string(value);
                    })),
                    Row({
                        Button("-1").onClick([&] { counter = counter.get() - 1; }),
                        Button("Reset").onClick([&] { counter.set(0); }),
                        Button("+1").onClick([&] { counter = counter.get() + 1; }),
                    }).spacing(8),
                }).spacing(12)
            ));
    });
}
```

For headless / CI rendering, replace `app->run(...)` with:

```cpp
app->renderToPng(builder, "preview.png", /*frames=*/4);
```

---

## Architecture

Auralis enforces strict one-way dependencies at the CMake target level:

```text
  Application / Examples  (links `auralis`)
            │
            ├── auralis_backend_imgui   (the only module touching BUI / ImGui)
            │
            └── auralis_headless
                  ├── auralis_widgets     (Text, Button, Flex, Card, Scaffold, Inputs, ListView, Overlays)
                  ├── auralis_core        (Widget, WidgetId/Key, WidgetTree::reconcile, Application)
                  ├── auralis_rendering   (Renderer, RenderContext, InputContext, TextMetrics)
                  ├── auralis_styling     (Color, TextStyle, BoxStyle, Theme presets, ThemeProvider)
                  ├── auralis_layout      (LayoutNode, FlexLayout, LayoutEngine, Constraints, EdgeInsets)
                  └── auralis_reactive    (Property, Binding, Computed, Subscription, ReactiveScheduler)
```

- **Widgets never call BUI or ImGui.** They emit `Renderer` draw calls (`drawRect`, `drawText`, `pushClipRect`/`popClipRect`).
- **Layout never touches rendering.** `auralis_layout` depends only on the C++20 standard library.
- **Reactive never touches UI.** `auralis_reactive` depends only on the C++20 standard library.

---

## Building, Testing & Examples

### Prerequisites

- C++20 compiler (currently verified on macOS Clang)
- CMake 3.20+ and Ninja/Make
- Internet access on first configure if building tests (CMake `FetchContent` pulls GoogleTest `v1.15.2`)

### Build & Run Tests

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target \
  auralis_tests auralis_backend_tests auralis_benchmark \
  auralis_example_hello_world auralis_example_counter auralis_example_flex_layout \
  auralis_example_reactive_binding auralis_example_dynamic_ui \
  auralis_example_components auralis_example_dashboard

ctest --test-dir build -R "^Auralis" --output-on-failure
```

Options:
- `-DAURALIS_BUILD_TESTS=OFF` — skip GoogleTest and test executables
- `-DAURALIS_BUILD_EXAMPLES=OFF` — skip example executables and benchmark

> **Note:** Build the Auralis targets above explicitly rather than running bare `cmake --build build` if your system Python is 3.9, because the vendored `3rd-src/BUI` Python bindings target requires Python 3.10+ (`Py_NewRef`).

### Run Examples

```sh
# Launch native desktop window
./build/auralis_example_dashboard

# Render offscreen PNGs (exits 0; ideal for headless CI)
./build/auralis_example_dashboard --screenshot dashboard.png --size 1280x800
./build/auralis_example_dashboard --theme material-dark --screenshot dashboard_dark.png
./build/auralis_example_components --screenshot components.png
./build/auralis_example_flex_layout --screenshot flex.png
```

Available examples:
- `auralis_example_hello_world` — minimal composition & centering
- `auralis_example_counter` — `Property<int>` + `Binding::map` counter
- `auralis_example_flex_layout` — grow, weighted shrink, wrap, gap, and margins
- `auralis_example_reactive_binding` — `Binding::map`, `Computed`, and `bindBidirectional`
- `auralis_example_dynamic_ui` — conditional mounting and keyed list reconciliation
- `auralis_example_components` — `Scaffold`, form controls, virtualized `ListView`, `Dialog`, `Popup`
- `auralis_example_dashboard` — full dashboard with live theme switching across all 6 presets

---

## Headless Benchmark

Measured with `./cmake-build-debug/auralis_benchmark` (Debug build `-O0`, pure `auralis_headless` without BUI/ImGui):

| Widgets | Nodes | Build | Forced Layout | Paint | Reactive Update | Peak RSS |
|---:|---:|---:|---:|---:|---:|---:|
| 100 | 101 | 0.55 ms | 0.15 ms | 0.001 ms | 0.66 µs | 2.2 MiB |
| 1,000 | 1,001 | 0.57 ms | 1.37 ms | 0.013 ms | 0.60 µs | 2.9 MiB |
| 10,000 | 10,001 | 5.73 ms | 13.62 ms | 0.127 ms | 0.62 µs | 8.7 MiB |

---

## Documentation

- [Architecture & Ownership Model](docs/architecture.md)
- [Declarative API Design](docs/api_design.md)
- [Flexbox Layout Engine](docs/layout.md)
- [Reactive Property & Binding System](docs/reactive.md)

---

## License

- **License**: Distributed under the **GNU General Public License v3.0** (see [`LICENSE`](LICENSE)).
