#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "auralis/core/BuildContext.hpp"
#include "auralis/core/Widget.hpp"
#include "auralis/core/WidgetTree.hpp"
#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/reactive/ReactiveScheduler.hpp"
#include "auralis/rendering/InputContext.hpp"
#include "auralis/rendering/RenderContext.hpp"
#include "auralis/rendering/Renderer.hpp"
#include "auralis/styling/Theme.hpp"

namespace auralis {

/** Window parameters handed to a platform backend. */
struct WindowOptions {
    std::string title = "Auralis";
    Size size{1280.0f, 800.0f};
};

/** What a headless render pass produced. */
struct HeadlessResult {
    Size size{};
    int frames = 0;
    /** Pixels that differ from the top left pixel: 0 for a blank surface. */
    std::size_t paintedPixels = 0;
    /** Non empty description of the pass, for logs and tests. */
    std::string summary;

    bool ok() const { return frames > 0 && !summary.empty(); }
    explicit operator bool() const { return ok(); }
};

/**
 * Hosts an Application: a native window with an event loop, or an offscreen
 * rasterizer. Backends own the renderer and the input state; the frame loop
 * itself lives in Application so the widget pipeline stays backend independent.
 */
class PlatformBackend {
public:
    /** Called once per frame with the surface size, between the backend's frame brackets. */
    using FrameCallback = std::function<void(Size viewport)>;

    virtual ~PlatformBackend() = default;

    virtual Renderer& renderer() = 0;
    virtual InputContext& input() = 0;

    /** Copies the backend's input state into `input()` for the frame that is about to run. */
    virtual void syncInput() = 0;

    /** True when this host can open a native window. */
    virtual bool supportsWindow() const = 0;

    /** Opens the native window and runs the event loop until it closes; false if it cannot. */
    virtual bool run(const WindowOptions& options, const FrameCallback& frame) = 0;

    /** Renders `frames` frames offscreen, without a window. */
    virtual HeadlessResult renderHeadless(const WindowOptions& options,
                                          int frames,
                                          const FrameCallback& frame) = 0;

    /** Writes the last headless frame as PNG. */
    virtual bool savePng(const std::string& path) = 0;

    /** Asks for one more frame; a no-op while no event loop is running. */
    virtual void requestFrame() = 0;
};

/**
 * Window, event loop and per frame pipeline (update -> layout -> paint).
 * The backend is created through a factory so that `auralis_core` never depends
 * on a concrete backend.
 */
class Application {
public:
    using BackendFactory = std::function<std::unique_ptr<PlatformBackend>()>;

    explicit Application(std::unique_ptr<PlatformBackend> backend);
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    /** Installs the backend used by `create()`. Backends call this when they are loaded. */
    static void setDefaultBackendFactory(BackendFactory factory);
    static bool hasDefaultBackend();
    /** Creates an application on the registered backend; nullptr when none is installed. */
    static std::unique_ptr<Application> create();

    Application& setTitle(std::string title);
    Application& setSize(int width, int height);
    Application& setTheme(Theme theme);

    const std::string& title() const { return title_; }
    Size size() const;
    Theme& theme() { return theme_; }
    const Theme& theme() const { return theme_; }

    PlatformBackend& backend() { return *backend_; }

    /**
     * Queues `task` to run on the UI thread at the start of the next frame.
     * Thread safe; the task itself always runs on the thread that drives frames.
     */
    void post(std::function<void()> task);
    /** Asks the backend to repaint (see PlatformBackend::requestFrame). */
    void requestFrame();

    /**
     * Length of the frame that is being painted, in seconds, clamped to a sane
     * range. Headless renders use a fixed 1/60 s step so results are reproducible.
     */
    float deltaTime() const { return deltaTime_; }

    /**
     * Scheduler every widget binding reports to. While a session runs its dirty
     * callback is wired to `requestFrame()`, and each frame flushes it first.
     */
    ReactiveScheduler& reactive() { return ReactiveScheduler::shared(); }

    /**
     * Marks reactive state dirty: the next frame relayouts, and a builder session
     * also rebuilds its tree and reconciles it.
     */
    void markDirty();

    /** Runs the native window loop until the window closes. Returns 0 on success. */
    int run(WidgetSlot root);
    /** Renders `frames` frames offscreen and reports what was drawn. */
    HeadlessResult renderHeadless(WidgetSlot root, int frames = 4);
    /** Headless render followed by a PNG export. */
    bool renderToPng(WidgetSlot root, const std::string& path, int frames = 4);

    /**
     * Declarative session: `builder` runs once up front and again only when
     * something reactive changed. The new tree is reconciled into the running
     * one, so unchanged widgets keep their identity and state; idle frames never
     * rebuild anything.
     */
    int run(std::function<WidgetSlot()> builder);
    HeadlessResult renderHeadless(std::function<WidgetSlot()> builder, int frames = 4);
    bool renderToPng(std::function<WidgetSlot()> builder, const std::string& path, int frames = 4);

private:
    bool beginSession(WidgetSlot root);
    bool beginSession(std::function<WidgetSlot()> builder);
    void installDirtyHook();
    void endSession();
    void frame(Size viewport);
    void drainPostedTasks();
    WindowOptions windowOptions() const;

    std::unique_ptr<PlatformBackend> backend_;
    WidgetTree tree_;
    Theme theme_ = Theme::light();
    std::string title_ = "Auralis";
    int width_ = 1280;
    int height_ = 800;

    std::mutex tasksMutex_;
    std::vector<std::function<void()>> tasks_;

    /** Only set by builder sessions; a set builder makes frames reconcile. */
    std::function<WidgetSlot()> builder_;
    bool rebuildPending_ = false;

    float deltaTime_ = kDefaultDeltaTime;
    bool fixedTimeStep_ = false;
    std::chrono::steady_clock::time_point lastFrameTime_{};
};

} // namespace auralis
