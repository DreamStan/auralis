#include "auralis/backend/imgui/ImGuiBackend.hpp"

namespace {

/**
 * Kept in a separate object file that consumers link directly (CMake object
 * library), so the registration is not dropped by the static linker.
 */
struct ImGuiBackendRegistration {
    ImGuiBackendRegistration() { auralis::backend::installImGuiBackend(); }
};

const ImGuiBackendRegistration kRegistration;

} // namespace
