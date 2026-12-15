#pragma once

#include "auralis/styling/Theme.hpp"

namespace auralis {

/** Context handed to `Widget::update`. */
class BuildContext {
public:
    explicit BuildContext(Theme& theme) : theme_(theme) {}

    Theme& theme() { return theme_; }
    const Theme& theme() const { return theme_; }

private:
    Theme& theme_;
};

} // namespace auralis
