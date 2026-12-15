# Auralis Layout: the Flexbox Engine

The layout engine lives entirely in `auralis_layout`. It has **no dependency** on
widgets, rendering, BUI or Dear ImGui: it is plain geometry plus two callbacks.
`auralis_layout` therefore stays unit testable with pure math and can be reused
by any front end.

Files:

| File | Content |
|---|---|
| `include/auralis/layout/LayoutTypes.hpp` | `Size`, `Rect`, `Point`, `Dimension`, `kInfinity` |
| `include/auralis/layout/Constraints.hpp` | box constraints (`tight`, `loose`, `unbounded`, `constrain`) |
| `include/auralis/layout/EdgeInsets.hpp` | padding / margin / border insets |
| `include/auralis/layout/FlexStyle.hpp` | `FlexStyle`, `FlexContainerStyle`, the flex enums |
| `include/auralis/layout/LayoutNode.hpp` | layout tree node (styles, children, callbacks, results) |
| `include/auralis/layout/FlexLayout.hpp` | the flexbox algorithm for one container |
| `include/auralis/layout/LayoutEngine.hpp` | Measure / Arrange driver, recursive nesting |

## Pipeline

```text
LayoutEngine::measure(node, constraints)      LayoutEngine::arrange(node, rect)
        |                                             |
        v                                             v
   FlexLayout::resolve(...)                     FlexLayout::resolve(...)
        |  per item: measureContent()                 |  line breaking again with the
        v                                             v  *final* container size
   LayoutNode::measuredSize                      LayoutNode::frame (+ recursion)
```

`measure` is pure sizing. `arrange` is placement: it assigns the node's frame and
then lays out nested containers against it. The two phases share the same
algorithm, so a container that is stretched to a different cross size while
arranging simply re-resolves its own children instead of using stale sizes.

A node with children is a container and is laid out by `FlexLayout`. A node
without children is a leaf and is sized through `LayoutNode::measureContent`.
A node with neither counts as an empty container, so padding alone contributes
to the measured size.

```cpp
LayoutNode text;                       // leaf
text.measureContent = [](const Constraints& c) { return c.constrain(Size{40.0f, 14.0f}); };

LayoutNode row;                        // container
row.container.direction = FlexDirection::Row;
row.container.gap = 8.0f;
row.addChild(text);

LayoutNode& root = row;
const Size size = LayoutEngine::measure(root, Constraints::loose(Size{300.0f, 100.0f}));
LayoutEngine::arrange(root, Rect{0.0f, 0.0f, 300.0f, 100.0f});
// text.frame is now final
```

`LayoutEngine::layout(node, constraints)` measures and arranges in one call, using
the measured size as the root frame. Use the explicit two calls when the root is
placed into a larger viewport (that is what `WidgetTree::layout` does for widgets).

## The algorithm, step by step

1. **Flex base size.** For every item the engine measures its content with an
   *unbounded* main axis (`LayoutNode::measureContent`, min/max widths and heights
   still apply). A container therefore never shrinks a big item before grow/shrink
   has seen it.
   The *cross* axis stays bounded by the space the parent can offer
   (`min(maxCross, availableCross - margins)`, never below the item's own
   `minCross`). Without that bound a wrapping child — a `Wrap` row inside a
   bounded column — would measure itself into a single line on an infinitely wide
   canvas, report one line of height and then overlap its siblings once it is
   arranged at the real width. Measure and arrange therefore agree on the wrapped
   height.
   - `basis = Dimension::px(n)` uses `n`.
   - `basis = Dimension::percent(p)` resolves against the container content box on
     the main axis, and falls back to the measured content size when that axis is
     unbounded. The child is then re-measured with a tight main axis so its cross
     size matches the final main size.
   - `basis = auto` uses the content size.
2. **Hypothetical main size** = base size clamped by `minWidth`/`minHeight`
   (main axis) and `maxWidth`/`maxHeight`.
3. **Line breaking** (`Wrap` / `WrapReverse`): items are appended to the current
   line while `sum(outer main) + gap` fits into the available main size. Margins
   and `gap` count towards the line. An item that does not fit alone stays on its
   own line and overflows. `NoWrap` keeps a single line.
4. **Flexible lengths, per line.** With `free = availableMain - sum(outer main) - gaps`:
   - `free > 0`: distribute by `grow`.
   - `free < 0`: distribute by `baseSize * shrink` — a larger item gives up more
     pixels, and a bigger shrink factor gives up more still.
   - `free == 0` or unbounded main axis: nothing moves.

   Distribution is a freeze-and-redistribute loop. Every unfrozen item gets
   `factor / totalFactor` of the remaining space; items that hit their min or max
   size are frozen at that bound, and the leftover is redistributed among the
   still unfrozen items. Every round freezes at least one item, so the loop
   terminates after at most `itemCount` rounds. Whatever cannot be distributed
   (all items frozen, or `shrink = 0`) simply overflows.
5. **Cross size.** A single line inside a definite cross axis (`NoWrap` while
   arranging) spans the whole content box, which is what makes `Stretch` fill the
   container. Wrapped lines are as tall as their tallest `outer cross` size.
6. **Main axis justification** (`Start`, `End`, `Center`, `SpaceBetween`,
   `SpaceAround`, `SpaceEvenly`) uses the free space left after flexible lengths,
   per line.
7. **Cross axis alignment**, per item (`alignSelf`, `Auto` falls back to
   `alignItems`):
   - `Start`: at the line's cross start.
   - `End`: `lineCross - outerCross` from the cross start.
   - `Center`: half of that.
   - `Stretch`: the item's cross size becomes the line's cross size minus its
     margins, clamped by its min/max cross size.
   - `Baseline`: `lineBaseline - itemBaseline`, where the item baseline comes from
     `LayoutNode::baseline` (distance from the item's cross start) and falls back
     to the item's cross end / content height when no callback is set.
     `lineBaseline` is the maximum baseline of all baseline aligned items.
8. **Line stacking.** Lines are stacked along the cross axis with `gap` between
   them. With `WrapReverse` the first line is placed at the cross *end*.
9. **Content size.** Main size = widest line, cross size = sum of line cross sizes
   plus the gaps, padding added by the engine.

### Output contract

- No negative sizes: every placement is clamped to `>= 0`.
- No `NaN`/`Inf`: unavailable (`Infinity`) inputs are handled explicitly, and the
  results are sanitized before they leave the engine.
- Overflow is preserved, not clipped: items may stick out of a container when
  `shrink` cannot cover the deficit or a `min` bound forces a larger size. Cross
  axis offsets are clamped at `0` so an oversized item always starts inside the
  container instead of jumping to a negative coordinate.
- `Zero` available space shrinks flexible items to their `min` size (usually `0`).

## Widgets

`Row` and `Column` are thin wrappers: `FlexWidget` builds one `LayoutNode` per
child (`FlexWidget.cpp`), delegates all math to `LayoutEngine`, and calls
`child->arrange(frame)` with the resulting frame. There is no second flex
implementation in the widget layer.

```cpp
Row({
    Text("title"),
    Spacer(),                                        // Expanded with grow = 1
    SizedBox(120, 24).flexShrink(0.0f),              // base 120, never gives in
    Container(Text("tag")).margin(EdgeInsets::only(0, 0, 0, 8)),
})
    .spacing(8)                    // gap
    .wrap(FlexWrap::Wrap)          // multi line
    .justify(JustifyContent::SpaceBetween)
    .align(AlignItems::Center)
    .padding(12);
```

Builders accept the same flex item overrides as `Widget`:
`flexStyle(...)`, `flexGrow(...)`, `flexShrink(...)`, `flexBasis(...)`,
`alignSelf(...)`, `margin(EdgeInsets)` / `margin(float)`. They are applied as
overrides, so a widget that already sets its own flex properties (for example
`Expanded`) only gets what the caller explicitly asked for.

`Widget` itself offers the same chainable setters for hand written trees.

## Tests

`tests/layout/FlexLayoutEngineTest.cpp` covers the algorithm with pure math
(no widget, no BUI): direction, grow/shrink including multi round freezing,
`baseSize * shrink` weighting, basis px/percent/auto, every justify and align
value, `alignSelf`, asymmetric margins, padding, gap, min/max on both axes,
`NoWrap`/`Wrap`/`WrapReverse`, per line justification, nesting three levels deep,
percentage sizing, and the zero space / overflow / invalid geometry boundaries.
