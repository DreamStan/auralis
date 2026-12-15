// Auralis benchmark: widget build, layout, paint, reactive
// update and memory for 100 / 1,000 / 10,000 widgets. Headless: no window, no
// BUI/ImGui, the renderer only counts draw calls.
#include <chrono>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#if defined(__APPLE__)
#include <sys/resource.h>
#endif

#include "auralis/auralis.hpp"

using namespace auralis;

namespace {

using Clock = std::chrono::steady_clock;

double toMillis(Clock::duration duration)
{
    return std::chrono::duration<double, std::milli>(duration).count();
}

/** Counts draw calls instead of rasterizing, so the numbers describe the pipeline. */
class CountingRenderer final : public Renderer {
public:
    void beginFrame() override
    {
        rects = 0;
        texts = 0;
    }
    void endFrame() override {}

    void drawText(const Rect&, const std::string&, const TextStyle&) override { ++texts; }
    void drawRect(const Rect&, const BoxStyle&) override { ++rects; }

    Size measureText(const std::string& text, const TextStyle& style) override
    {
        return Size{static_cast<float>(text.size()) * style.fontSize * 0.55f, style.fontSize * 1.25f};
    }

    void pushClipRect(const Rect&) override {}
    void popClipRect() override {}

    std::size_t rects = 0;
    std::size_t texts = 0;
};

std::size_t countWidgets(const Widget& widget)
{
    std::size_t count = 1;
    for (const Widget* child : widget.children()) {
        count += countWidgets(*child);
    }
    return count;
}

/** Peak resident set size of the process, in bytes. */
std::size_t residentBytes()
{
#if defined(__APPLE__)
    struct rusage usage {};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<std::size_t>(usage.ru_maxrss); // bytes on macOS
    }
#endif
    return 0;
}

/** `count` leaf widgets plus one bound Text that a reactive update can notify. */
WidgetPtr buildTree(std::size_t count, Property<int>& counter)
{
    std::vector<WidgetSlot> rows;
    rows.reserve(count);
    rows.push_back(Text(counter.binding().map([](int value) { return "counter: " + std::to_string(value); })));
    for (std::size_t index = 0; index + 1 < count; ++index) {
        rows.push_back(Text("item " + std::to_string(index)).fontSize(12.0f));
    }
    return Column(std::move(rows)).spacing(2.0f).padding(8.0f).build();
}

struct Measurement {
    std::size_t widgets = 0;
    std::size_t nodes = 0;
    double build = 0.0;
    double layout = 0.0;
    double render = 0.0;
    double reactive = 0.0;
    std::size_t rss = 0;
};

Measurement run(std::size_t count)
{
    constexpr int kIterations = 5;
    constexpr int kUpdates = 1000;

    Property<int> counter{0};
    CountingRenderer renderer;
    Theme theme = Theme::light();
    InputContext input;
    RenderContext context{renderer, theme, input};
    const Size viewport{960.0f, 600.0f};

    Measurement result;
    result.widgets = count;

    const Clock::time_point buildStart = Clock::now();
    WidgetTree tree(buildTree(count, counter));
    tree.mount();
    result.build = toMillis(Clock::now() - buildStart);

    // Warm up, then measure a forced re-layout (the tree caches otherwise).
    tree.layout(viewport);
    const Clock::time_point layoutStart = Clock::now();
    for (int iteration = 0; iteration < kIterations; ++iteration) {
        tree.markLayoutDirty();
        tree.layout(viewport);
    }
    result.layout = toMillis(Clock::now() - layoutStart) / kIterations;

    const Clock::time_point renderStart = Clock::now();
    for (int iteration = 0; iteration < kIterations; ++iteration) {
        renderer.beginFrame();
        tree.paint(context);
    }
    result.render = toMillis(Clock::now() - renderStart) / kIterations;

    // One property write notifies every subscribed widget; nothing else runs.
    const Clock::time_point reactiveStart = Clock::now();
    for (int update = 0; update < kUpdates; ++update) {
        counter.set(update);
    }
    ReactiveScheduler::shared().flush();
    result.reactive = toMillis(Clock::now() - reactiveStart) / kUpdates;

    result.nodes = countWidgets(*tree.root());
    result.rss = residentBytes();
    return result;
}

} // namespace

int main()
{
    std::printf("Auralis headless benchmark (%s build)\n\n",
#if defined(NDEBUG)
                "release"
#else
                "debug"
#endif
    );

    std::printf("%9s %9s %12s %12s %12s %14s %10s\n",
                "widgets",
                "nodes",
                "build(ms)",
                "layout(ms)",
                "render(ms)",
                "reactive(us)",
                "peakRSS(MiB)");
    std::printf("%s\n", std::string(88, '-').c_str());

    for (const std::size_t count : {std::size_t{100}, std::size_t{1000}, std::size_t{10000}}) {
        const Measurement measurement = run(count);
        std::printf("%9zu %9zu %12.3f %12.3f %12.3f %14.3f %10.1f\n",
                    measurement.widgets,
                    measurement.nodes,
                    measurement.build,
                    measurement.layout,
                    measurement.render,
                    measurement.reactive * 1000.0,
                    static_cast<double>(measurement.rss) / (1024.0 * 1024.0));
    }

    std::printf(
        "\nbuild    = builder -> widget tree, including mount\n"
        "layout   = forced measure + arrange (layout cache disabled on purpose)\n"
        "render   = one frame of paint through a counting renderer\n"
        "reactive = one Property assignment notifying the bound Text widget\n"
        "peakRSS  = process peak resident set after the run (monotonic)\n");
    return 0;
}
