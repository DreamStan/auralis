#pragma once

#include "auralis/styling/Color.hpp"

namespace auralis {

enum class TextAlign {
    Left,
    Center,
    Right
};

enum class FontWeight {
    Normal,
    Medium,
    Bold
};

struct TextStyle {
    float fontSize = 14.0f;
    FontWeight fontWeight = FontWeight::Normal;
    Color color = Color::Black;
    TextAlign align = TextAlign::Left;

    bool operator==(const TextStyle&) const = default;
};

} // namespace auralis
