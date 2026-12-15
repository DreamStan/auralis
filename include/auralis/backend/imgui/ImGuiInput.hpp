#pragma once

#include "auralis/rendering/InputContext.hpp"

namespace auralis::backend {

/** Copies one frame of Dear ImGui input state into an auralis InputContext. */
class ImGuiInput {
public:
    void sync(InputContext& input);
};

} // namespace auralis::backend
