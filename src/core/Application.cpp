#include "auralis/core/Application.hpp"

#include <algorithm>
#include <chrono>

#include "auralis/rendering/RenderContext.hpp"
#include "auralis/styling/BoxStyle.hpp"

namespace auralis {

namespace {

Application::BackendFactory& defaultBackendFactory()
{
    static Application::BackendFactory factory;
    return factory;
}

} // namespace

Application::Application(std::unique_ptr<PlatformBackend> backend) : backend_(std::move(backend))
{
}

Application::~Application()
{
    endSession();
}

void Application::setDefaultBackendFactory(BackendFactory factory)
{
    defaultBackendFactory() = std::move(factory);
}

bool Application::hasDefaultBackend()
{
    return static_cast<bool>(defaultBackendFactory());
}

std::unique_ptr<Application> Application::create()
{
    BackendFactory& factory = defaultBackendFactory();
    if (!factory) {
        return nullptr;
    }
    std::unique_ptr<PlatformBackend> backend = factory();
    if (!backend) {
        return nullptr;
    }
    return std::make_unique<Application>(std::move(backend));
}

Application& Application::setTitle(std::string title)
{
    title_ = std::move(title);
    return *this;
}

Application& Application::setSize(int width, int height)
{
    width_ = std::max(1, width);
    height_ = std::max(1, height);
    return *this;
}

Application& Application::setTheme(Theme theme)
{
    theme_ = std::move(theme);
    return *this;
}

Size Application::size() const
{
    return Size{static_cast<float>(width_), static_cast<float>(height_)};
}

void Application::post(std::function<void()> task)
{
    if (!task) {
        return;
    }
    {
        const std::lock_guard<std::mutex> lock(tasksMutex_);
        tasks_.push_back(std::move(task));
    }
    // A posted task usually changes state that the tree renders: relayout.
    tree_.markLayoutDirty();
    requestFrame();
}

void Application::requestFrame()
{
    backend_->requestFrame();
}

int Application::run(WidgetSlot root)
{
    fixedTimeStep_ = false;
    if (!backend_->supportsWindow() || !beginSession(std::move(root))) {
        return 1;
    }
    const bool opened = backend_->run(windowOptions(), [this](Size viewport) { frame(viewport); });
    endSession();
    return opened ? 0 : 1;
}

HeadlessResult Application::renderHeadless(WidgetSlot root, int frames)
{
    // Offscreen passes run as fast as the CPU allows: use a fixed step instead of
    // the measured wall clock time so the result does not depend on the machine.
    fixedTimeStep_ = true;
    HeadlessResult result;
    if (!beginSession(std::move(root))) {
        result.summary = "no root widget";
        return result;
    }
    result = backend_->renderHeadless(windowOptions(),
                                      std::max(1, frames),
                                      [this](Size viewport) { frame(viewport); });
    endSession();
    return result;
}

bool Application::renderToPng(WidgetSlot root, const std::string& path, int frames)
{
    const HeadlessResult result = renderHeadless(std::move(root), frames);
    return result.ok() && backend_->savePng(path);
}

int Application::run(std::function<WidgetSlot()> builder)
{
    fixedTimeStep_ = false;
    if (!backend_->supportsWindow() || !beginSession(std::move(builder))) {
        return 1;
    }
    const bool opened = backend_->run(windowOptions(), [this](Size viewport) { frame(viewport); });
    endSession();
    return opened ? 0 : 1;
}

HeadlessResult Application::renderHeadless(std::function<WidgetSlot()> builder, int frames)
{
    fixedTimeStep_ = true;
    HeadlessResult result;
    if (!beginSession(std::move(builder))) {
        result.summary = "no root widget";
        return result;
    }
    result = backend_->renderHeadless(windowOptions(),
                                      std::max(1, frames),
                                      [this](Size viewport) { frame(viewport); });
    endSession();
    return result;
}

bool Application::renderToPng(std::function<WidgetSlot()> builder,
                              const std::string& path,
                              int frames)
{
    const HeadlessResult result = renderHeadless(std::move(builder), frames);
    return result.ok() && backend_->savePng(path);
}

void Application::markDirty()
{
    rebuildPending_ = static_cast<bool>(builder_);
    tree_.markLayoutDirty();
    requestFrame();
}

WindowOptions Application::windowOptions() const
{
    WindowOptions options;
    options.title = title_;
    options.size = size();
    return options;
}

bool Application::beginSession(WidgetSlot root)
{
    WidgetPtr widget = root.take();
    if (!widget) {
        return false;
    }
    tree_.setRoot(std::move(widget));
    tree_.mount();
    installDirtyHook();
    return true;
}

bool Application::beginSession(std::function<WidgetSlot()> builder)
{
    if (!builder) {
        return false;
    }
    builder_ = std::move(builder);
    WidgetPtr widget = builder_().take();
    if (!widget) {
        builder_ = nullptr;
        return false;
    }
    tree_.setRoot(std::move(widget));
    tree_.mount();
    installDirtyHook();
    return true;
}

void Application::installDirtyHook()
{
    // Reactive updates ask for a repaint (and, in a builder session, for a
    // rebuild); they never paint or lay out on their own.
    ReactiveScheduler::shared().setOnDirty([this] { markDirty(); });
}

void Application::endSession()
{
    ReactiveScheduler::shared().setOnDirty(nullptr);
    builder_ = nullptr;
    rebuildPending_ = false;
    tree_.setRoot(WidgetPtr{});
}

void Application::frame(Size viewport)
{
    const auto now = std::chrono::steady_clock::now();
    if (fixedTimeStep_ || lastFrameTime_ == std::chrono::steady_clock::time_point{}) {
        deltaTime_ = kDefaultDeltaTime;
    }
    else {
        const float seconds = std::chrono::duration<float>(now - lastFrameTime_).count();
        // A window that was dragged or a debugger pause must not jump the animation.
        deltaTime_ = std::clamp(seconds, 0.0f, 0.05f);
    }
    lastFrameTime_ = now;

    ReactiveScheduler::shared().flush();
    drainPostedTasks();
    backend_->syncInput();

    if (!tree_.root()) {
        return;
    }

    if (builder_ && rebuildPending_) {
        rebuildPending_ = false;
        // Reconciliation keeps every unchanged widget instance alive.
        tree_.reconcile(builder_());
    }

    BuildContext buildContext{theme_};
    tree_.update(buildContext);
    tree_.layout(viewport);

    Renderer& renderer = backend_->renderer();
    RenderContext context{
        renderer, theme_, backend_->input(), deltaTime_, [this] { requestFrame(); }};

    renderer.beginFrame();
    if (!theme_.background.isTransparent()) {
        BoxStyle background;
        background.background = theme_.background;
        renderer.drawRect(Rect{0.0f, 0.0f, viewport.width, viewport.height}, background);
    }
    tree_.paint(context);
    renderer.endFrame();
}

void Application::drainPostedTasks()
{
    std::vector<std::function<void()>> pending;
    {
        const std::lock_guard<std::mutex> lock(tasksMutex_);
        pending.swap(tasks_);
    }
    for (std::function<void()>& task : pending) {
        task();
    }
}

} // namespace auralis
