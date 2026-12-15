#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "auralis/layout/LayoutTypes.hpp"

namespace auralis {

struct PointerEvent {
    float x = 0.0f;
    float y = 0.0f;
    bool pressed = false;
    bool released = false;
    int button = 0;
};

/** Key codes the framework understands, independent of the platform. */
enum class Key : int {
    Enter = 1,
    Escape,
    Tab,
    Backspace,
    Space,
    Delete,
    Home,
    End,
    Left,
    Right,
    Up,
    Down
};

struct KeyEvent {
    int key = 0;
    bool pressed = false;
    bool released = false;
    bool shift = false;
    bool ctrl = false;
    bool alt = false;
};

/**
 * Per frame input state plus the hot/active/focused bookkeeping that widgets share.
 * The host calls `beginFrame()` once before injecting the events of the frame, then
 * paints. Transient edges (press/release) stay valid for the whole frame.
 */
class InputContext {
public:
    using InteractionId = std::uint64_t;

    InputContext() = default;

    void beginFrame();

    // Pointer
    void setPointerPosition(float x, float y);
    void clearPointer();
    bool hasPointer() const { return hasPointer_; }
    Point pointerPosition() const { return Point{pointerX_, pointerY_}; }
    void setPointerDown(bool down, int button = 0);
    bool isPointerDown(int button = 0) const;
    bool pointerPressed() const { return pointerPressed_; }
    bool pointerReleased() const { return pointerReleased_; }
    int pointerButton() const { return pointerButton_; }
    /** Wheel delta accumulated for this frame. */
    float scrollX() const { return scrollX_; }
    float scrollY() const { return scrollY_; }
    void setScroll(float x, float y);
    /** True when the pointer is over `rect`; false while the pointer is unknown. */
    bool hitTest(const Rect& rect) const;

    // Keyboard
    void setKeyDown(int key, bool down, bool shift = false, bool ctrl = false, bool alt = false);
    bool isKeyDown(int key) const;
    bool keyPressed(int key) const;
    bool keyReleased(int key) const;
    const std::vector<KeyEvent>& keyEvents() const { return keyEvents_; }

    // Text typed this frame (UTF-8)
    void appendTextInput(std::string_view utf8) { textInput_.append(utf8); }
    const std::string& textInput() const { return textInput_; }

    // Widget interaction bookkeeping
    InteractionId hot() const { return hot_; }
    void setHot(InteractionId id) { hot_ = id; }
    InteractionId active() const { return active_; }
    void setActive(InteractionId id) { active_ = id; }
    void clearActive() { active_ = 0; }

    // Focus
    InteractionId focused() const { return focused_; }
    bool isFocused(InteractionId id) const { return id != 0 && focused_ == id; }
    void requestFocus(InteractionId id) { focused_ = id; }
    void clearFocus() { focused_ = 0; }

private:
    static constexpr int kMaxButtons = 3;

    float pointerX_ = 0.0f;
    float pointerY_ = 0.0f;
    bool hasPointer_ = false;
    bool pointerDown_[kMaxButtons] = {false, false, false};
    bool pointerPressed_ = false;
    bool pointerReleased_ = false;
    int pointerButton_ = 0;

    float scrollX_ = 0.0f;
    float scrollY_ = 0.0f;

    std::unordered_map<int, bool> keysDown_;
    std::vector<KeyEvent> keyEvents_;
    std::string textInput_;

    InteractionId hot_ = 0;
    InteractionId active_ = 0;
    InteractionId focused_ = 0;
};

} // namespace auralis
