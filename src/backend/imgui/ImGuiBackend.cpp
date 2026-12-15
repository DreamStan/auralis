#include "auralis/backend/imgui/ImGuiBackend.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <thread>

#include "BUI_kit.h"
#include "bui_png.h"
#include "imgui.h"
#include "imgui_impl_bui.h"

#include "auralis/backend/imgui/ImGuiInput.hpp"
#include "auralis/backend/imgui/ImGuiRenderer.hpp"
#include "auralis/rendering/TextMetrics.hpp"

namespace auralis::backend {

struct ImGuiBackend::Impl {
    ImGuiRenderer renderer;
    ImGuiInput inputBridge;
    InputContext input;

    ImGui_ImplBUI_App* app = nullptr;
    BuiRaster* raster = nullptr;
    bool ownsRaster = false;

    Size viewport{};
    PlatformBackend::FrameCallback frameCallback;
    bool metricsInstalled = false;
    bool loopRunning = false;
    std::thread::id loopThread;

    void updateViewport()
    {
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        viewport = resolveFrameSize(display.x,
                                    display.y,
                                    raster ? static_cast<float>(BUI_raster_width(raster)) : 0.0f,
                                    raster ? static_cast<float>(BUI_raster_height(raster)) : 0.0f);
    }

    void releaseRaster()
    {
        if (ownsRaster && raster) {
            BUI_raster_free(raster);
        }
        raster = nullptr;
        ownsRaster = false;
    }

    void teardown()
    {
        if (app) {
            ImGui_ImplBUI_DestroyApp(app);
            app = nullptr;
        }
        releaseRaster();
        frameCallback = {};
        loopRunning = false;
    }

    static void frameThunk(void* user) { static_cast<Impl*>(user)->onFrame(); }

    void onFrame()
    {
        if (!metricsInstalled) {
            // Layout runs before paint and has no renderer at hand: bridge the
            // ImGui font metrics into TextMetrics for the duration of the backend.
            TextMetrics::setMeasureFn([this](const std::string& text, const TextStyle& style) {
                return renderer.measureText(text, style);
            });
            metricsInstalled = true;
        }
        updateViewport();
        if (frameCallback) {
            frameCallback(viewport);
        }
    }
};

Size resolveFrameSize(float displayWidth, float displayHeight, float rasterWidth, float rasterHeight)
{
    if (displayWidth > 0.0f && displayHeight > 0.0f) {
        return Size{displayWidth, displayHeight};
    }
    return Size{std::max(0.0f, rasterWidth), std::max(0.0f, rasterHeight)};
}

namespace {

int positiveExtent(float value)
{
    return std::max(1, static_cast<int>(value));
}

} // namespace

ImGuiBackend::ImGuiBackend() : impl_(std::make_unique<Impl>())
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
}

ImGuiBackend::~ImGuiBackend()
{
    impl_->teardown();
    if (impl_->metricsInstalled) {
        TextMetrics::setMeasureFn({});
    }
    ImGui::DestroyContext();
}

Renderer& ImGuiBackend::renderer()
{
    return impl_->renderer;
}

InputContext& ImGuiBackend::input()
{
    return impl_->input;
}

void ImGuiBackend::syncInput()
{
    impl_->inputBridge.sync(impl_->input);
}

bool ImGuiBackend::supportsWindow() const
{
    return BK_window_supported() != 0;
}

bool ImGuiBackend::run(const WindowOptions& options, const FrameCallback& frame)
{
    if (!supportsWindow()) {
        return false;
    }

    Impl& impl = *impl_;
    impl.teardown();
    impl.frameCallback = frame;
    impl.app = ImGui_ImplBUI_CreateApp(options.title.c_str(),
                                       positiveExtent(options.size.width),
                                       positiveExtent(options.size.height),
                                       &Impl::frameThunk,
                                       &impl);
    if (!impl.app) {
        impl.frameCallback = {};
        return false;
    }
    BKWindow* window = ImGui_ImplBUI_AppWindow(impl.app);
    if (!window) {
        impl.teardown();
        return false;
    }
    impl.raster = BK_window_raster(window); // owned by the window, freed with the app
    impl.ownsRaster = false;
    impl.updateViewport();

    impl.loopRunning = true;
    impl.loopThread = std::this_thread::get_id();
    ImGui_ImplBUI_RunApp(impl.app);
    impl.loopRunning = false;
    impl.teardown();
    return true;
}

HeadlessResult ImGuiBackend::renderHeadless(const WindowOptions& options,
                                            int frames,
                                            const FrameCallback& frame)
{
    Impl& impl = *impl_;
    impl.teardown();

    const int width = positiveExtent(options.size.width);
    const int height = positiveExtent(options.size.height);

    HeadlessResult result;
    impl.frameCallback = frame;
    impl.app = ImGui_ImplBUI_CreateHeadlessApp(&Impl::frameThunk, &impl);
    if (!impl.app) {
        impl.frameCallback = {};
        result.summary = "could not create the BUI ImGui app";
        return result;
    }
    impl.raster = BUI_raster_create(width, height);
    if (!impl.raster) {
        impl.teardown();
        result.summary = "could not create the BUI raster";
        return result;
    }
    impl.ownsRaster = true;
    impl.updateViewport();

    BKContext* context = ImGui_ImplBUI_AppContext(impl.app);
    impl.loopRunning = true;
    impl.loopThread = std::this_thread::get_id();
    for (int i = 0; i < frames; ++i) {
        BK_render(context, impl.raster, width, height, i == 0);
    }
    impl.loopRunning = false;

    std::size_t differing = 0;
    const auto* pixels = BUI_raster_pixels(impl.raster);
    if (pixels) {
        const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
        const std::uint32_t first = pixels[0];
        for (std::size_t i = 1; i < count; ++i) {
            if (pixels[i] != first) {
                ++differing;
            }
        }
    }

    result.size = impl.viewport;
    result.frames = frames;
    result.paintedPixels = differing;
    result.summary = "rendered " + std::to_string(frames) + " frames at " + std::to_string(width) +
                     "x" + std::to_string(height) + ", " + std::to_string(differing) +
                     " differing pixels, " + std::to_string(ImGui_ImplBUI_FrameCount()) +
                     " imgui frames";
    return result;
}

bool ImGuiBackend::savePng(const std::string& path)
{
    Impl& impl = *impl_;
    if (!impl.raster || path.empty()) {
        return false;
    }
    const auto* pixels = BUI_raster_pixels(impl.raster);
    if (!pixels) {
        return false;
    }
    return bui_png_write(path.c_str(),
                         pixels,
                         BUI_raster_width(impl.raster),
                         BUI_raster_height(impl.raster)) != 0;
}

void ImGuiBackend::requestFrame()
{
    Impl& impl = *impl_;
    if (!impl.app || !impl.loopRunning) {
        return;
    }
    // BUI's frame request touches the window: only forward it from the loop thread.
    if (std::this_thread::get_id() != impl.loopThread) {
        return;
    }
    ImGui_ImplBUI_RequestFrames(1);
}

void installImGuiBackend()
{
    Application::setDefaultBackendFactory(
        []() -> std::unique_ptr<PlatformBackend> { return std::make_unique<ImGuiBackend>(); });
}

} // namespace auralis::backend
