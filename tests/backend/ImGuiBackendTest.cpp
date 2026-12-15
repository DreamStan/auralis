// Backend resize behaviour: the viewport a frame is laid out against must already be
// the new size on the very first frame after a resize (no one frame lag, no double
// render). Headless: no window, but the real ImGuiBackend for the size resolution and a
// platform backend that reproduces BUI's callback order for the frame loop.
#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "auralis/auralis.hpp"
#include "auralis/backend/imgui/ImGuiBackend.hpp"

using namespace auralis;
using auralis::backend::resolveFrameSize;

namespace {

/** Records the size each layout pass arranges it at. */
class BoundsProbe final : public Widget {
public:
    explicit BoundsProbe(std::shared_ptr<std::vector<Size>> log) : log_(std::move(log)) {}

    Size measure(const Constraints& constraints) override
    {
        return constraints.constrain(Size{10.0f, 10.0f});
    }
    void arrange(const Rect& bounds) override
    {
        setBounds(bounds);
        log_->push_back(bounds.size());
    }
    void paint(RenderContext& context) override
    {
        BoxStyle box;
        box.background = context.theme().primary;
        context.renderer().drawRect(bounds(), box);
    }

private:
    std::shared_ptr<std::vector<Size>> log_;
};

/** Counts the frames a renderer is opened for. */
class CountingRenderer final : public Renderer {
public:
    void beginFrame() override { ++frames; }
    void endFrame() override {}
    void drawText(const Rect&, const std::string&, const TextStyle&) override { ++texts; }
    void drawRect(const Rect&, const BoxStyle&) override { ++rects; }
    Size measureText(const std::string& text, const TextStyle& style) override
    {
        return Size{static_cast<float>(text.size()) * style.fontSize * 0.55f, style.fontSize * 1.25f};
    }
    void pushClipRect(const Rect&) override {}
    void popClipRect() override {}

    int frames = 0;
    int texts = 0;
    int rects = 0;
};

/**
 * Backend that reproduces the order BUI uses: the frame hook runs *before* the surface
 * is resized, so the backend has to report the new size to the callback itself instead of
 * reading the (still stale) surface afterwards.
 */
class ResizingBackend final : public PlatformBackend {
public:
    explicit ResizingBackend(std::vector<Size> sizes) : sizes_(std::move(sizes)) {}

    Renderer& renderer() override { return renderer_; }
    InputContext& input() override { return input_; }
    void syncInput() override {}

    bool supportsWindow() const override { return false; }
    bool run(const WindowOptions&, const FrameCallback&) override { return false; }

    HeadlessResult renderHeadless(const WindowOptions&, int frames, const FrameCallback& frame) override
    {
        HeadlessResult result;
        for (int index = 0; index < frames; ++index) {
            const std::size_t slot = std::min(static_cast<std::size_t>(index), sizes_.size() - 1);
            frame(sizes_[slot]);  // the callback lays out and paints this frame
            surface_ = sizes_[slot]; // the surface resize lands *after* the callback
        }
        result.size = surface_;
        result.frames = frames;
        result.summary = "resizing fake";
        return result;
    }

    bool savePng(const std::string&) override { return false; }
    void requestFrame() override {}

    /** Frame and draw-call counters of the fake surface. */
    const CountingRenderer& counter() const { return renderer_; }

private:
    std::vector<Size> sizes_;
    Size surface_{};
    CountingRenderer renderer_;
    InputContext input_;
};

} // namespace

TEST(ImGuiBackend, FrameSizePrefersTheDisplaySizeOverAStaleRaster)
{
    // A resize is in flight: BUI resizes the raster after the frame hook, so the raster
    // still reports the old size while ImGui already knows the new window rect.
    EXPECT_EQ(resolveFrameSize(800.0f, 600.0f, 400.0f, 300.0f), (Size{800.0f, 600.0f}));
    EXPECT_EQ(resolveFrameSize(3456.0f, 2234.0f, 1920.0f, 1080.0f), (Size{3456.0f, 2234.0f}));

    // No usable display size yet (first frame): fall back to the raster.
    EXPECT_EQ(resolveFrameSize(0.0f, 0.0f, 400.0f, 300.0f), (Size{400.0f, 300.0f}));
    EXPECT_EQ(resolveFrameSize(1.0f, 0.0f, 400.0f, 300.0f), (Size{400.0f, 300.0f}));

    // Both agree: identical either way.
    EXPECT_EQ(resolveFrameSize(640.0f, 480.0f, 640.0f, 480.0f), (Size{640.0f, 480.0f}));

    // Defensive: never hand a negative size to the layout engine.
    EXPECT_EQ(resolveFrameSize(0.0f, 0.0f, -1.0f, -1.0f), (Size{0.0f, 0.0f}));
}

TEST(ImGuiBackend, ViewportAndLayoutFollowAResizeInTheSameFrame)
{
    const auto log = std::make_shared<std::vector<Size>>();
    auto backend = std::make_unique<ResizingBackend>(
        std::vector<Size>{Size{400.0f, 300.0f}, Size{800.0f, 600.0f}, Size{800.0f, 600.0f}});
    ResizingBackend* fake = backend.get();

    Application app(std::move(backend));
    const HeadlessResult result = app.renderHeadless(WidgetSlot{std::make_unique<BoundsProbe>(log)}, 3);
    EXPECT_TRUE(result.ok());
    EXPECT_EQ(result.frames, 3);

    // One layout per *change*: the first frame at the new size is already laid out at the
    // new size (no stale frame), and the third frame is served by the layout cache.
    ASSERT_EQ(log->size(), 2u);
    EXPECT_EQ((*log)[0], (Size{400.0f, 300.0f}));
    EXPECT_EQ((*log)[1], (Size{800.0f, 600.0f}));

    // ... and each frame is painted exactly once, never twice.
    EXPECT_EQ(fake->counter().frames, 3);
    EXPECT_EQ(result.size, (Size{800.0f, 600.0f}));
}

TEST(ImGuiBackend, ResizeFrameIsPaintedOnce)
{
    const auto log = std::make_shared<std::vector<Size>>();
    auto backend = std::make_unique<ResizingBackend>(std::vector<Size>{Size{200.0f, 100.0f}});
    ResizingBackend* fake = backend.get();

    Application app(std::move(backend));
    app.renderHeadless(WidgetSlot{std::make_unique<BoundsProbe>(log)}, 5);

    // A steady size must not trigger repaints of its own: one frame in, one frame out
    // (the application paints its background plus the probe, once per frame).
    EXPECT_EQ(fake->counter().frames, 5);
    EXPECT_EQ(log->size(), 1u);
    EXPECT_EQ(fake->counter().rects, 5 * 2);
}

TEST(ImGuiBackend, RealBackendReportsTheNewSizeOnTheFirstFrame)
{
    // The real BUI/ImGui backend: the viewport handed to the very first frame callback is
    // already the requested size, so a resize never lays out one frame behind.
    auralis::backend::ImGuiBackend backend;
    std::vector<Size> viewports;

    WindowOptions options;
    options.size = Size{700.0f, 520.0f};
    const HeadlessResult result =
        backend.renderHeadless(options, 2, [&viewports](Size viewport) { viewports.push_back(viewport); });

    ASSERT_EQ(viewports.size(), 2u);
    EXPECT_EQ(viewports[0], (Size{700.0f, 520.0f}));
    EXPECT_EQ(viewports[1], (Size{700.0f, 520.0f}));
    EXPECT_EQ(result.size, (Size{700.0f, 520.0f}));
}
