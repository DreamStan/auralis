#include "auralis/backend/imgui/ImGuiInput.hpp"

#include <string>

#include "imgui.h"

namespace auralis::backend {

namespace {

struct KeyMapping {
    ImGuiKey imguiKey;
    Key auralisKey;
};

constexpr KeyMapping kKeyMappings[] = {
    {ImGuiKey_Enter, Key::Enter},
    {ImGuiKey_Escape, Key::Escape},
    {ImGuiKey_Tab, Key::Tab},
    {ImGuiKey_Backspace, Key::Backspace},
    {ImGuiKey_Space, Key::Space},
    {ImGuiKey_Delete, Key::Delete},
    {ImGuiKey_Home, Key::Home},
    {ImGuiKey_End, Key::End},
    {ImGuiKey_LeftArrow, Key::Left},
    {ImGuiKey_RightArrow, Key::Right},
    {ImGuiKey_UpArrow, Key::Up},
    {ImGuiKey_DownArrow, Key::Down},
};

void appendUtf8(std::string& out, unsigned int codepoint)
{
    if (codepoint < 0x80u) {
        out.push_back(static_cast<char>(codepoint));
    }
    else if (codepoint < 0x800u) {
        out.push_back(static_cast<char>(0xC0u | (codepoint >> 6)));
        out.push_back(static_cast<char>(0x80u | (codepoint & 0x3Fu)));
    }
    else if (codepoint < 0x10000u) {
        out.push_back(static_cast<char>(0xE0u | (codepoint >> 12)));
        out.push_back(static_cast<char>(0x80u | ((codepoint >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (codepoint & 0x3Fu)));
    }
    else {
        out.push_back(static_cast<char>(0xF0u | (codepoint >> 18)));
        out.push_back(static_cast<char>(0x80u | ((codepoint >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((codepoint >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (codepoint & 0x3Fu)));
    }
}

} // namespace

void ImGuiInput::sync(InputContext& input)
{
    input.beginFrame();

    ImGuiIO& io = ImGui::GetIO();

    if (io.MousePos.x > -FLT_MAX * 0.5f && io.MousePos.y > -FLT_MAX * 0.5f) {
        input.setPointerPosition(io.MousePos.x, io.MousePos.y);
    }
    else {
        input.clearPointer();
    }

    for (int button = 0; button < 3; ++button) {
        input.setPointerDown(io.MouseDown[button], button);
    }

    input.setScroll(io.MouseWheelH, io.MouseWheel);

    const bool shift = io.KeyShift;
    const bool ctrl = io.KeyCtrl;
    const bool alt = io.KeyAlt;
    for (const KeyMapping& mapping : kKeyMappings) {
        input.setKeyDown(static_cast<int>(mapping.auralisKey),
                         ImGui::IsKeyDown(mapping.imguiKey),
                         shift,
                         ctrl,
                         alt);
    }

    std::string text;
    for (ImWchar character : io.InputQueueCharacters) {
        appendUtf8(text, static_cast<unsigned int>(character));
    }
    if (!text.empty()) {
        input.appendTextInput(text);
    }
    io.InputQueueCharacters.resize(0);
}

} // namespace auralis::backend
