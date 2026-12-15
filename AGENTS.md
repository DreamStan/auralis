# Auralis — Agent Guide

Auralis is a modular C++20 declarative UI framework (Flexbox layout, reactive `Property`/`Binding`/`Computed`, tree reconciliation, and a swappable rendering backend currently backed by Dear ImGui on vendored `3rd-src/BUI`).

## Where to Read Next

Read only the doc matching your task:

- **Architecture, ownership, frame loop, module boundaries** → `docs/architecture.md`
- **Adding or modifying widgets, builders, themes, `Application`** → `docs/api_design.md`
- **Flexbox math, `LayoutNode`, `FlexLayout`, `LayoutEngine`** → `docs/layout.md`
- **`Property`, `Binding`, `Computed`, `Subscription`, `ReactiveScheduler`** → `docs/reactive.md`

## Module Boundaries (Enforced by CMake)

Respect the one-way dependency graph; never introduce upward or cyclic includes:

```text
auralis_reactive                                    (std only)
auralis_layout                                      (std only)
auralis_styling                                     (std only)
auralis_rendering   -> layout, styling
auralis_core        -> layout, rendering, reactive
auralis_widgets     -> core, layout, styling, rendering, reactive
auralis_headless    -> aggregates the 6 targets above
auralis_backend_imgui -> PUBLIC auralis_headless, PRIVATE bui::imgui
auralis             -> aggregates auralis_headless + auralis_backend_imgui
```

- **Backend isolation**: Only `src/backend/imgui/*` (and `tests/backend/*`) may include `imgui.h`, `imgui_impl_bui.h`, `BUI_kit.h`, or `bui_png.h`. Public headers under `include/auralis/`—including `include/auralis/backend/imgui/`—must stay free of BUI/ImGui headers.
- **No Dear ImGui widgets or layout**: `ImGuiRenderer` draws solely via `ImDrawList`; all layout goes through `auralis_layout`, all input through `InputContext`.

## Build & Test Commands

Build explicit Auralis targets rather than bare `cmake --build` (vendored `3rd-src/BUI` optional Python bindings fail against Python 3.9):

```sh
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug --target \
  auralis_tests auralis_backend_tests auralis_benchmark \
  auralis_example_hello_world auralis_example_counter auralis_example_flex_layout \
  auralis_example_reactive_binding auralis_example_dynamic_ui \
  auralis_example_components auralis_example_dashboard -j 8

ctest --test-dir cmake-build-debug -R "^Auralis" --output-on-failure
```

- Filter CTest with `-R "^Auralis"` (`Auralis.*` headless tests + `AuralisBackend.*` backend tests) so vendored BUI tests are excluded.
- Verify rendering headlessly without blocking on a GUI window:
  `./cmake-build-debug/auralis_example_dashboard --screenshot /tmp/out.png --size 1280x800 --theme material-dark`
- Run headless perf sanity check: `./cmake-build-debug/auralis_benchmark`

## Code Style & Conventions

- **Standard & warnings**: C++20 (`CMAKE_CXX_EXTENSIONS OFF`). Every Auralis target compiles cleanly with `-Wall -Wextra -Wpedantic` (MSVC `/W4 /utf-8`)—zero warnings allowed.
- **File layout**:
  - Public API headers live in `include/auralis/<module>/<Name>.hpp`; private implementation headers (e.g. `src/widgets/WidgetsInternal.hpp`, `ModernWidgetsInternal.hpp`) stay under `src/`.
  - Every header under `include/auralis/` must compile standalone (`c++ -std=c++20 -fsyntax-only -Iinclude`).
  - Use `#pragma once` in all headers.
- **Naming**:
  - `PascalCase`: classes, structs, enums, enum values, template type parameters (`FlexDirection::Row`, `WidgetTree`).
  - `camelCase`: functions, methods, local variables, public struct fields (`fontSize`, `updateProps`, `borderRadius`).
  - `trailing_`: private class data members (`bounds_`, `children_`, `layoutDirty_`).
  - `kPascalCase`: constants (`kInfinity`, `kShadowLayers`).
  - `lowercase`: namespaces (`auralis`, `auralis::backend`, `auralis::detail`).
- **Formatting**:
  - 4-space indentation, no tabs.
  - Opening `{` on a new line for out-of-line function/method definitions; same line for classes, structs, namespaces, lambdas, and control flow. Place `else` on its own line (`}\nelse {`).
  - Include order in `.cpp`: matching public/internal header → C++ standard headers (`<...>`) → `"auralis/..."` → private `"<module>/..."`.
- **Comments**:
  - Concise `/** ... */` doc comments on public types and non-obvious public methods.
  - Inline `//` comments explain *why*, never *what*. Never leave `TODO`, `FIXME`, or placeholder stubs.
- **Ownership & RAII**:
  - `WidgetTree` owns widgets exclusively with `std::unique_ptr<Widget>` (`WidgetPtr`); avoid raw `new`/`delete` and unnecessary `std::shared_ptr`.
  - `WidgetSlot` moves its `mutable WidgetPtr` on copy to support `Column({Text("A"), Button("B")})` with `std::initializer_list`; treat `WidgetSlot` as single-use.
  - Use `std::shared_ptr` only for shared reactive state (`PropertyState`, `ObservableValue`) and `std::weak_ptr` to break cycles and guard observer lifetime.
  - Store `Subscription` as a widget member so destruction automatically unsubscribes.

## Key Invariants & Gotchas

- **Reconciliation (`updateProps`)**: Every concrete `Widget` subclass must implement `updateProps(Widget& incoming)` calling `Widget::updateProps(incoming)` first. Preserve runtime state (focus, caret, scroll offset, hover/press transition, user-edited values) when reconciled; in direct-value mode, overwrite local state only when the incoming declarative value actually changed.
- **Duplicate sibling keys**: `WidgetTree::reconcile` rejects duplicate non-empty `WidgetKey` values under the same parent with `std::invalid_argument` before mutating the live tree.
- **Theme-aware painting**: Never hardcode `Color::White` or `Color::Black` for text or control wells. Read tokens from `context.theme()` (`background`, `surface`, `surfaceVariant`, `text`, `textSecondary`, `onPrimary`, `border`, `primary`, `shadow`) so all 6 presets—especially `dark`, `materialDark`, `fluentDark`—keep readable contrast.
- **Layout & paint separation**: Keep `measure()` and `arrange()` free of draw calls or side effects, and keep `paint()` free of layout math. Use `TextMetrics::measure(...)` during `measure()`.
- **Reactive thread model**: `Property<T>` is intentionally lock-free and UI-thread-only. Background threads must marshal state updates through `Application::post(...)`.
- **Resize viewport timing**: In `ImGuiBackend::onFrame()`, always read the current frame size from `ImGui::GetIO().DisplaySize` (not `BUI_raster_width/height`), because BUI resizes its raster *after* the custom frame callback runs.
- **Local `3rd-src/BUI` adjustments**: Avoid modifying `3rd-src/BUI` unless fixing a backend/host defect. Currently two local adjustments exist for macOS Retina resize smoothness: `kit/intern/kit_window_cocoa.m` renders stale rasters in `drawRect:` during `zoom:`/`inLiveResize`, and root `CMakeLists.txt` compiles `bui_gpu` with `-O2` in Debug builds.

## Testing & Definition of Done

- Put unit tests for core, layout, reactive, styling, and widgets in `tests/` (linked only to `auralis_headless`, using `tests/support/MockRenderer.hpp` and `Harness`).
- Put BUI/ImGui integration and headless render tests in `tests/backend/` (linked to `auralis`).
- Before considering any change complete:
  1. All modified/new public headers compile standalone with `-std=c++20 -fsyntax-only -Iinclude -Wall -Wextra -Wpedantic`.
  2. All Auralis targets build with 0 errors and 0 warnings.
  3. `ctest --test-dir cmake-build-debug -R "^Auralis" --output-on-failure` passes 100%.
  4. Zero `imgui.h` / `BUI_kit.h` references exist outside `src/backend/imgui/` and `tests/backend/`.
  5. If visual rendering or layout changed, run affected examples with `--screenshot` and confirm non-blank PNG output.

## Unimplemented Features (Backlog)

> **Maintenance Rule**: Once a feature below is fully implemented and passes every item in **Testing & Definition of Done**, **remove its entry from this section in `AGENTS.md`** and move/check it off (`- [x]`) under `Features` in `README.md`.

### Widgets & Rendering

- **`Image` widget & texture abstraction**: Add an opaque `TextureId` + `Renderer::drawImage(const Rect&, TextureId, ...)` (and image/texture loader hook) in `auralis_rendering`, implement BUI texture loading/caching/freeing in `auralis_backend_imgui`, add `Image` widget builder (`include/auralis/widgets/Image.hpp`) with fit/aspect-ratio modes and `updateProps`, plus headless + backend tests.
- **`Button` focus lifecycle & keyboard activation**: Add `.onFocus(...)` and `.onBlur(...)` on `Button`, track focus via `InputContext`, paint a theme-aware focus ring, and trigger `onClick` on `Enter`/`Space` when focused.
- **Multi-line `Text` wrapping & truncation**: Support soft line wrapping against bounded `Constraints::maxWidth` in `TextMetrics` / `ImGuiRenderer` / `TextWidget`, plus optional `maxLines` and ellipsis truncation.
- **Variable-height virtualized `ListView`**: Extend `ListView` beyond fixed `itemHeight` to support estimated/measured per-item heights, prefix-sum/Fenwick offset lookup, and optional section/sticky headers without breaking O(visible) per-frame work.
- **Global Overlay / Portal layer & modal focus trap**: Move `Dialog` and `Popup` presentation to a viewport-level overlay pass managed by `WidgetTree` / `RenderContext` so overlays always paint above all siblings, intercept background pointer events, and trap Tab focus while open.
- **`DrawCommand` buffered rendering**: Introduce `include/auralis/rendering/DrawCommand.hpp` so widgets can record draw commands into a command buffer supporting z-layer ordering, clipping scopes, and backend submission batching.

### Input & Editing

- **Global Tab focus traversal**: Build a deterministic focus order across focusable widgets (`Button`, `TextField`, `Checkbox`, `RadioButton`, `Slider`, `ComboBox`) supporting `Tab` / `Shift+Tab` cycling inside `WidgetTree` / `InputContext`.
- **`TextField` selection, clipboard & undo/redo**: Support Shift+arrow and mouse-drag selection ranges, selection highlight painting, Ctrl/Cmd+C/V/X via `PlatformBackend` clipboard hooks (bridged to BUI clipboard), Ctrl/Cmd+A select-all, and bounded undo/redo history.
- **Nested `ScrollView` wheel-event consumption**: Track whether an inner `ScrollView` / `ListView` consumed the current frame's scroll delta in `InputContext` so parent scroll containers do not scroll simultaneously.
- **Drag & Drop input abstraction**: Add drag source/payload/target events to `InputContext`, bridge OS/pointer drag gestures in `ImGuiInput`, and provide minimal draggable/drop-target widget support.

### Architecture, Reactive & Animation

- **Application `Page`, `ViewModel`, and `Navigation` stack**: Add declarative route/page stack push/pop/replace transitions and lightweight `ViewModel` lifecycle scoping in `auralis_core`.
- **Incremental subtree layout & dirty-rectangle repaint**: Track per-widget layout/paint dirty flags and tight-constraint relayout boundaries in `WidgetTree` so mutations only re-measure affected subtrees and pass dirty rects to `Renderer`.
- **Automatic dependency tracking for `Computed<T>`**: Maintain a thread-local evaluation stack during `Computed` evaluation so `Property<T>::get()` automatically registers dependencies without requiring an explicit dependency list (while keeping explicit lists supported).
- **General property animation & timeline system**: Extend beyond `Button` hover/press lerp to a lightweight reusable animation primitive (easing curves, duration, implicit transitions for colors/offsets/opacity) that remains zero-CPU when idle.
- **Multi-window / multi-`Application` support**: Isolate ImGui context per `ImGuiBackend` instance (using explicit context scoping on every callback) and support multiple concurrent native windows in one process.

### Platform & CI Verification

- **Cross-platform & Release build verification**: Verify clean builds (0 errors, 0 warnings) and 100% `ctest -R "^Auralis"` pass on **Windows (MSVC `/W4 /utf-8`)**, **Linux (GCC & Clang)**, and **CMake Release** builds, and document verified toolchains in `README.md`.
