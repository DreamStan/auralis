#pragma once

#include <functional>

#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/rendering/InputContext.hpp"
#include "auralis/rendering/Renderer.hpp"
#include "auralis/styling/Theme.hpp"

namespace auralis {

/** Frame time used headless and whenever a real frame time is not available. */
inline constexpr float kDefaultDeltaTime = 1.0f / 60.0f;

/**
 * Everything a widget needs while painting: drawing, theme, input and time.
 *
 * `deltaTime` is the length of the frame that is being painted (clamped by the
 * host), so widgets can advance small state transitions without any animation
 * engine. `requestFrame` asks the host for another frame; it is a no-op in a
 * headless pass, which is why an animation may only *request*, never assume.
 */
class RenderContext {
public:
    using FrameRequest = std::function<void()>;

    RenderContext(Renderer& renderer,
                  Theme& theme,
                  InputContext& input,
                  float deltaTime = kDefaultDeltaTime,
                  FrameRequest requestFrame = {})
        : renderer_(renderer), theme_(theme), input_(input), deltaTime_(deltaTime),
          requestFrame_(std::move(requestFrame))
    {
    }

    Renderer& renderer() { return renderer_; }
    const Renderer& renderer() const { return renderer_; }

    Theme& theme() { return theme_; }
    const Theme& theme() const { return theme_; }

    InputContext& input() { return input_; }
    const InputContext& input() const { return input_; }

    /** Length of the frame being painted, in seconds. */
    float deltaTime() const { return deltaTime_; }

    /** Asks the host for another frame (an animation is still running). */
    void requestFrame() const
    {
        if (requestFrame_) {
            requestFrame_();
        }
    }

    /** Same drawing surface, input and time, but another theme (ThemeProvider). */
    RenderContext withTheme(Theme& theme) const
    {
        return RenderContext(renderer_, theme, input_, deltaTime_, requestFrame_);
    }

    void pushClipRect(const Rect& rect) { renderer_.pushClipRect(rect); }
    void popClipRect() { renderer_.popClipRect(); }

private:
    Renderer& renderer_;
    Theme& theme_;
    InputContext& input_;
    float deltaTime_;
    FrameRequest requestFrame_;
};

} // namespace auralis
