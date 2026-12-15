#pragma once

#include "auralis/layout/EdgeInsets.hpp"
#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

enum class FlexDirection {
    Row,
    Column
};

enum class JustifyContent {
    Start,
    End,
    Center,
    SpaceBetween,
    SpaceAround,
    SpaceEvenly
};

enum class AlignItems {
    Start,
    End,
    Center,
    Stretch,
    Baseline
};

enum class AlignSelf {
    Auto,
    Start,
    End,
    Center,
    Stretch,
    Baseline
};

enum class FlexWrap {
    NoWrap,
    Wrap,
    WrapReverse
};

/**
 * Per-item flex properties.
 * Phase 1 consumes grow, min/max width/height and alignSelf.
 * shrink, basis and margin are already modelled but only take effect once the
 * full flexbox engine (Phase 2) lands.
 */
struct FlexStyle {
    float grow = 0.0f;
    float shrink = 1.0f;

    Dimension basis = Dimension::autoValue();

    float minWidth = 0.0f;
    float minHeight = 0.0f;

    float maxWidth = kInfinity;
    float maxHeight = kInfinity;

    AlignSelf alignSelf = AlignSelf::Auto;

    EdgeInsets margin{};
};

/**
 * Container level flex properties.
 * Phase 1 implements direction, justifyContent, alignItems (baseline treated as
 * start) and padding. `gap` is applied as `spacing()`; `wrap` is modelled but
 * wrapping itself is Phase 2.
 */
struct FlexContainerStyle {
    FlexDirection direction = FlexDirection::Row;

    JustifyContent justifyContent = JustifyContent::Start;

    AlignItems alignItems = AlignItems::Stretch;

    FlexWrap wrap = FlexWrap::NoWrap;

    float gap = 0.0f;

    EdgeInsets padding{};
};

} // namespace auralis
