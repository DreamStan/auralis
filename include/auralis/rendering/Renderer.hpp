#pragma once

#include <string>

#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/styling/BoxStyle.hpp"
#include "auralis/styling/TextStyle.hpp"

namespace auralis {

/**
 * Backend independent drawing surface.
 * Applies no layout: every rectangle is already resolved by the layout engine.
 */
class Renderer {
public:
    virtual ~Renderer() = default;

    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;

    virtual void drawText(const Rect& rect, const std::string& text, const TextStyle& style) = 0;
    virtual void drawRect(const Rect& rect, const BoxStyle& style) = 0;

    /** Intrinsic text size for the given style. */
    virtual Size measureText(const std::string& text, const TextStyle& style) = 0;

    virtual void pushClipRect(const Rect& rect) = 0;
    virtual void popClipRect() = 0;
};

} // namespace auralis
