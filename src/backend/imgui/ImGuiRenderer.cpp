#include "auralis/backend/imgui/ImGuiRenderer.hpp"

#include <algorithm>

#include "imgui.h"

namespace auralis::backend {

namespace {

/** Faux bold: Dear ImGui's BUI font has a single weight, so bold is drawn twice. */
constexpr float kFauxBoldOffset = 0.7f;

/** Layers a soft shadow is built from; more layers read as a smoother gradient. */
constexpr int kShadowLayers = 4;

ImU32 toImU32(const Color& color)
{
    const auto channel = [](float value) {
        return static_cast<int>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f);
    };
    return IM_COL32(channel(color.r), channel(color.g), channel(color.b), channel(color.a));
}

float resolvedFontSize(const TextStyle& style)
{
    return style.fontSize > 0.0f ? style.fontSize : ImGui::GetFontSize();
}

Size measureWithFont(const std::string& text, const TextStyle& style)
{
    if (text.empty()) {
        return Size{0.0f, resolvedFontSize(style)};
    }
    ImFont* font = ImGui::GetFont();
    const float fontSize = resolvedFontSize(style);
    const ImVec2 size =
        font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.c_str(), text.c_str() + text.size());
    const float bold = style.fontWeight == FontWeight::Bold ? kFauxBoldOffset : 0.0f;
    return Size{size.x + bold, size.y};
}

} // namespace

void ImGuiRenderer::beginFrame()
{
    while (!clipStack_.empty()) {
        popClipRect();
    }
}

void ImGuiRenderer::endFrame()
{
    while (!clipStack_.empty()) {
        popClipRect();
    }
}

void ImGuiRenderer::drawRect(const Rect& rect, const BoxStyle& style)
{
    if (rect.isEmpty() || (!style.hasBackground() && !style.hasBorder() && !style.hasShadow())) {
        return;
    }
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    const ImVec2 min(rect.x, rect.y);
    const ImVec2 max(rect.right(), rect.bottom());
    const float rounding = std::max(0.0f, style.borderRadius);

    if (style.hasShadow()) {
        // Nested rounded rectangles, each one translucent: the overlap accumulates
        // into a soft gradient without any shadow texture or extra state.
        const Color layerColor = style.shadowColor.withAlpha(style.shadowColor.a / kShadowLayers);
        const ImU32 color = toImU32(layerColor);
        const float offsetY = style.elevation * 0.5f;
        // A box with an opaque fill paints over the inner part of every shadow layer
        // anyway, so only the band between the box edge and `spread` is ever visible.
        // Stroking that band (ImGui strokes a closed path inwards, so a path at `spread`
        // covers exactly [0, spread]) accumulates pixel for pixel like the filled
        // version while blending "edge length x elevation" pixels instead of "box area x
        // layers": at Retina full screen the filled version alone costs tens of millions
        // of alpha blends per frame, the stroked one a few hundred thousand.
        const bool opaque = style.hasBackground() && style.background.a >= 0.99f;
        const float step = style.elevation / static_cast<float>(kShadowLayers);
        for (int layer = kShadowLayers; layer >= 1; --layer) {
            const float spread = step * static_cast<float>(layer);
            const ImVec2 shadowMin(min.x - spread, min.y - spread + offsetY);
            const ImVec2 shadowMax(max.x + spread, max.y + spread + offsetY);
            if (opaque) {
                drawList->AddRect(shadowMin, shadowMax, color, rounding + spread, 0, std::max(1.0f, spread));
            }
            else {
                drawList->AddRectFilled(shadowMin, shadowMax, color, rounding + spread);
            }
        }
    }

    if (style.hasBackground()) {
        drawList->AddRectFilled(min, max, toImU32(style.background), rounding);
    }
    if (style.hasBorder()) {
        drawList->AddRect(min, max, toImU32(style.borderColor), rounding, 0, style.borderWidth);
    }
}

void ImGuiRenderer::drawText(const Rect& rect, const std::string& text, const TextStyle& style)
{
    if (text.empty() || rect.isEmpty()) {
        return;
    }
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    ImFont* font = ImGui::GetFont();
    const float fontSize = resolvedFontSize(style);
    const Size textSize = measureWithFont(text, style);

    float x = rect.x;
    switch (style.align) {
    case TextAlign::Center:
        x = rect.x + (rect.width - textSize.width) * 0.5f;
        break;
    case TextAlign::Right:
        x = rect.right() - textSize.width;
        break;
    case TextAlign::Left:
        break;
    }
    // Vertically centered in the given box.
    const float y = rect.y + (rect.height - textSize.height) * 0.5f;

    const ImU32 color = toImU32(style.color);
    const char* begin = text.c_str();
    const char* end = begin + text.size();
    drawList->AddText(font, fontSize, ImVec2(x, y), color, begin, end);
    if (style.fontWeight == FontWeight::Bold) {
        drawList->AddText(font, fontSize, ImVec2(x + kFauxBoldOffset, y), color, begin, end);
    }
}

Size ImGuiRenderer::measureText(const std::string& text, const TextStyle& style)
{
    return measureWithFont(text, style);
}

void ImGuiRenderer::pushClipRect(const Rect& rect)
{
    clipStack_.push_back(rect);
    ImGui::GetBackgroundDrawList()->PushClipRect(ImVec2(rect.x, rect.y),
                                                 ImVec2(rect.right(), rect.bottom()),
                                                 true);
}

void ImGuiRenderer::popClipRect()
{
    if (clipStack_.empty()) {
        return;
    }
    clipStack_.pop_back();
    ImGui::GetBackgroundDrawList()->PopClipRect();
}

} // namespace auralis::backend
