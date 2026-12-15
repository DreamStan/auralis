#pragma once

#include <memory>
#include <string>

#include "auralis/core/Application.hpp"

namespace auralis::backend {

/**
 * Size the frame callback must lay out against for this frame.
 *
 * BUI runs the frame hook (`bk_custom_frames`) *before* it resizes the raster
 * (`BUI_raster_begin_frame`), so `BUI_raster_width/height` still describe the previous
 * size while a resize is in flight; using them would make every resize frame lay out
 * one size behind. `ImGui::GetIO().DisplaySize` is already the new window rect. The
 * raster size is only the fallback for a frame without a valid display size (the very
 * first frame, or a headless pass before BUI's ImGui frame ran).
 */
Size resolveFrameSize(float displayWidth, float displayHeight, float rasterWidth, float rasterHeight);

/**
 * Dear ImGui on BUI: a native window (ImGui_ImplBUI_CreateApp) or an offscreen
 * BUI raster (CreateHeadlessApp + BK_render), with PNG export.
 */
class ImGuiBackend final : public PlatformBackend {
public:
    ImGuiBackend();
    ~ImGuiBackend() override;

    ImGuiBackend(const ImGuiBackend&) = delete;
    ImGuiBackend& operator=(const ImGuiBackend&) = delete;

    Renderer& renderer() override;
    InputContext& input() override;
    void syncInput() override;

    bool supportsWindow() const override;
    bool run(const WindowOptions& options, const FrameCallback& frame) override;
    HeadlessResult renderHeadless(const WindowOptions& options,
                                  int frames,
                                  const FrameCallback& frame) override;
    bool savePng(const std::string& path) override;
    void requestFrame() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/** Registers ImGuiBackend as the default backend of Application. */
void installImGuiBackend();

} // namespace auralis::backend
