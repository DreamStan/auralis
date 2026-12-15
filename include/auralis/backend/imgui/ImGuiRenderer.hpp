#pragma once

#include <string>
#include <vector>

#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/rendering/Renderer.hpp"
#include "auralis/styling/BoxStyle.hpp"
#include "auralis/styling/TextStyle.hpp"

namespace auralis::backend {

/**
 * Draws Auralis widgets with ImDrawList on the background draw list.
 * Auralis owns the layout; no Dear ImGui widget or automatic layout is used.
 */
class ImGuiRenderer final : public Renderer {
public:
    void beginFrame() override;
    void endFrame() override;

    void drawText(const Rect& rect, const std::string& text, const TextStyle& style) override;
    void drawRect(const Rect& rect, const BoxStyle& style) override;

    Size measureText(const std::string& text, const TextStyle& style) override;

    void pushClipRect(const Rect& rect) override;
    void popClipRect() override;

private:
    std::vector<Rect> clipStack_;
};

} // namespace auralis::backend
