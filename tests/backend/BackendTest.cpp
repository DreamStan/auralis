#include <gtest/gtest.h>

#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <utility>

#include "auralis/auralis.hpp"
#include "auralis/backend/imgui/ImGuiBackend.hpp"
#include "imgui.h"

using namespace auralis;

namespace {

WidgetPtr sampleUi()
{
    const Theme theme = Theme::light();
    return Column({
               Text("Auralis backend").fontSize(24).bold(),
               Container(SizedBox(Dimension::percent(100.0f), 6.0f))
                   .background(theme.primary)
                   .borderRadius(3.0f),
               Row({
                   Text("left").fontSize(13).color(theme.textSecondary),
                   Spacer(),
                   Button("Right"),
               })
                   .spacing(8),
           })
        .padding(16)
        .spacing(12)
        .build();
}

/** Queues one page of mouse input for the next frame: position, press, release. */
void postClick(Application& app, float x, float y)
{
    app.post([x, y] { ImGui::GetIO().AddMousePosEvent(x, y); });
    app.post([] { ImGui::GetIO().AddMouseButtonEvent(0, true); });
    app.post([] { ImGui::GetIO().AddMouseButtonEvent(0, false); });
}

bool readPngHeader(const std::string& path, unsigned char (&header)[8])
{
    std::ifstream file(path, std::ios::binary);
    if (!file.good()) {
        return false;
    }
    file.read(reinterpret_cast<char*>(header), 8);
    return file.gcount() == 8;
}

} // namespace

TEST(Backend, HeadlessRenderDrawsPixels)
{
    const std::unique_ptr<Application> app = Application::create();
    ASSERT_NE(app, nullptr);
    app->setSize(400, 300);

    const HeadlessResult result = app->renderHeadless(sampleUi(), 4);

    EXPECT_TRUE(result.ok());
    EXPECT_GT(result.paintedPixels, 0u);
    EXPECT_FALSE(result.summary.empty());
    EXPECT_FLOAT_EQ(result.size.width, 400.0f);
    EXPECT_FLOAT_EQ(result.size.height, 300.0f);
    EXPECT_EQ(result.frames, 4);
    std::printf("headless: %s\n", result.summary.c_str());
}

TEST(Backend, RenderToPngWritesAValidPng)
{
    const std::unique_ptr<Application> app = Application::create();
    ASSERT_NE(app, nullptr);
    app->setSize(320, 200);

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "auralis_backend_test.png";
    ASSERT_TRUE(app->renderToPng(sampleUi(), path.string(), 3));

    unsigned char header[8] = {};
    ASSERT_TRUE(readPngHeader(path.string(), header));
    EXPECT_EQ(header[0], 0x89);
    EXPECT_EQ(header[1], 'P');
    EXPECT_EQ(header[2], 'N');
    EXPECT_EQ(header[3], 'G');
    EXPECT_EQ(header[4], 0x0D);
    EXPECT_EQ(header[5], 0x0A);
    EXPECT_EQ(header[6], 0x1A);
    EXPECT_EQ(header[7], 0x0A);
    EXPECT_GT(std::filesystem::file_size(path), 100u);
    std::filesystem::remove(path);
}

TEST(Backend, PostRunsInTheFrameLoopFromAnotherThread)
{
    const std::unique_ptr<Application> app = Application::create();
    ASSERT_NE(app, nullptr);
    app->setSize(200, 120);

    std::atomic<int> runs{0};
    std::thread::id taskThread;

    std::thread worker([&app, &runs, &taskThread] {
        app->post([&runs, &taskThread] {
            taskThread = std::this_thread::get_id();
            runs.fetch_add(1);
        });
    });
    worker.join();

    EXPECT_EQ(runs.load(), 0);
    app->renderHeadless(Text("post"), 3);
    EXPECT_EQ(runs.load(), 1);
    EXPECT_EQ(taskThread, std::this_thread::get_id());

    app->renderHeadless(Text("post"), 2);
    EXPECT_EQ(runs.load(), 1);
}

TEST(Backend, SimulatedClickRunsButtonCallback)
{
    const std::unique_ptr<Application> app = Application::create();
    ASSERT_NE(app, nullptr);
    app->setSize(320, 200);

    int count = 0;
    auto root = Button("Increment").onClick([&count] { ++count; });

    postClick(*app, 160.0f, 100.0f);
    app->renderHeadless(std::move(root), 4);

    EXPECT_EQ(count, 1);
}

TEST(Backend, SimulatedClickOnTheCounterUiUpdatesTheState)
{
    const std::unique_ptr<Application> app = Application::create();
    ASSERT_NE(app, nullptr);
    app->setSize(320, 200);

    int count = 0;
    // The button is the first child of the column, spanning the full width.
    auto root = Column({
                    Button("Increment").onClick([&count] { ++count; }),
                    Text([&count] { return "Count: " + std::to_string(count); }),
                })
                    .spacing(8);

    postClick(*app, 160.0f, 10.0f);
    const HeadlessResult result = app->renderHeadless(std::move(root), 4);

    EXPECT_EQ(count, 1);
    EXPECT_GT(result.paintedPixels, 0u);
}

TEST(Backend, PngRenderSurvivesSeveralSessions)
{
    const std::unique_ptr<Application> app = Application::create();
    ASSERT_NE(app, nullptr);
    app->setSize(160, 120);

    for (int round = 0; round < 3; ++round) {
        const HeadlessResult result = app->renderHeadless(Text("again"), 2);
        EXPECT_TRUE(result.ok());
        EXPECT_GT(result.paintedPixels, 0u);
    }
}
