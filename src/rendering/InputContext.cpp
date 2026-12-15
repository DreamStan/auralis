#include "auralis/rendering/InputContext.hpp"

#include <algorithm>

namespace auralis {

namespace {

constexpr int kButtonCount = 3;

int clampButton(int button)
{
    return std::clamp(button, 0, kButtonCount - 1);
}

} // namespace

void InputContext::beginFrame()
{
    pointerPressed_ = false;
    pointerReleased_ = false;
    scrollX_ = 0.0f;
    scrollY_ = 0.0f;
    keyEvents_.clear();
    textInput_.clear();
    hot_ = 0;
}

void InputContext::setPointerPosition(float x, float y)
{
    pointerX_ = x;
    pointerY_ = y;
    hasPointer_ = true;
}

void InputContext::clearPointer()
{
    hasPointer_ = false;
    pointerX_ = 0.0f;
    pointerY_ = 0.0f;
}

void InputContext::setPointerDown(bool down, int button)
{
    const int index = clampButton(button);
    if (pointerDown_[index] == down) {
        return;
    }
    pointerDown_[index] = down;
    pointerButton_ = index;
    if (down) {
        pointerPressed_ = true;
    }
    else {
        pointerReleased_ = true;
    }
}

bool InputContext::isPointerDown(int button) const
{
    return pointerDown_[clampButton(button)];
}

void InputContext::setScroll(float x, float y)
{
    scrollX_ = x;
    scrollY_ = y;
}

bool InputContext::hitTest(const Rect& rect) const
{
    return hasPointer_ && rect.contains(pointerX_, pointerY_);
}

void InputContext::setKeyDown(int key, bool down, bool shift, bool ctrl, bool alt)
{
    const bool wasDown = isKeyDown(key);
    if (wasDown == down) {
        return;
    }
    keysDown_[key] = down;
    KeyEvent event;
    event.key = key;
    event.pressed = down;
    event.released = !down;
    event.shift = shift;
    event.ctrl = ctrl;
    event.alt = alt;
    keyEvents_.push_back(event);
}

bool InputContext::isKeyDown(int key) const
{
    const auto found = keysDown_.find(key);
    return found != keysDown_.end() && found->second;
}

bool InputContext::keyPressed(int key) const
{
    return std::any_of(keyEvents_.begin(), keyEvents_.end(), [key](const KeyEvent& event) {
        return event.key == key && event.pressed;
    });
}

bool InputContext::keyReleased(int key) const
{
    return std::any_of(keyEvents_.begin(), keyEvents_.end(), [key](const KeyEvent& event) {
        return event.key == key && event.released;
    });
}

} // namespace auralis
