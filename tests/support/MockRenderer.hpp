#pragma once

#include <string>
#include <utility>
#include <vector>

#include "auralis/auralis.hpp"

namespace auralis::test {

struct TextDraw {
    Rect rect;
    std::string text;
    TextStyle style;
};

struct RectDraw {
    Rect rect;
    BoxStyle style;
};

/** Records every draw call; deterministic text measurement. */
class MockRenderer final : public Renderer {
public:
    void beginFrame() override { ++frameCount; }
    void endFrame() override {}

    void drawText(const Rect& rect, const std::string& text, const TextStyle& style) override
    {
        texts.push_back(TextDraw{rect, text, style});
    }

    void drawRect(const Rect& rect, const BoxStyle& style) override
    {
        rects.push_back(RectDraw{rect, style});
    }

    Size measureText(const std::string& text, const TextStyle& style) override
    {
        return Size{static_cast<float>(text.size()) * style.fontSize * 0.55f, style.fontSize * 1.25f};
    }

    void pushClipRect(const Rect& rect) override
    {
        ++clipPushCount;
        clipStack.push_back(rect);
    }

    void popClipRect() override
    {
        ++clipPopCount;
        if (!clipStack.empty()) {
            clipStack.pop_back();
        }
    }

    void clear()
    {
        texts.clear();
        rects.clear();
        clipStack.clear();
        clipPushCount = 0;
        clipPopCount = 0;
    }

    std::vector<TextDraw> texts;
    std::vector<RectDraw> rects;
    std::vector<Rect> clipStack;
    /** Push/pop calls of the current frame; equal counts mean a balanced clip. */
    int clipPushCount = 0;
    int clipPopCount = 0;
    int frameCount = 0;
};

/** Renderer + theme + input + tree, wired for one headless test. */
struct Harness {
    explicit Harness(WidgetPtr root) { tree.setRoot(std::move(root)); }

    void frame(Size viewport)
    {
        input.beginFrame();
        renderer.clear();
        tree.layout(viewport);
        tree.paint(context);
    }

    void moveTo(Point position)
    {
        input.beginFrame();
        input.setPointerPosition(position.x, position.y);
        tree.paint(context);
    }

    void press(Point position)
    {
        input.beginFrame();
        input.setPointerPosition(position.x, position.y);
        input.setPointerDown(true);
        tree.paint(context);
    }

    void release(Point position)
    {
        input.beginFrame();
        input.setPointerPosition(position.x, position.y);
        input.setPointerDown(false);
        tree.paint(context);
    }

    void click(Point position)
    {
        press(position);
        release(position);
    }

    /** Requests for another frame (animations); widgets only *request*, never assume. */
    int frameRequests = 0;

    MockRenderer renderer;
    Theme theme = Theme::light();
    InputContext input;
    RenderContext context{renderer, theme, input, kDefaultDeltaTime, [this] { ++frameRequests; }};
    WidgetTree tree;
};

} // namespace auralis::test
