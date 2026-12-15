#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <utility>

#include "auralis/auralis.hpp"

namespace auralis::examples {

struct Options {
    std::string screenshot;
    /** Optional theme preset name, interpreted by the example that supports themes. */
    std::string theme;
    int frames = 4;
    int width = 960;
    int height = 600;
};

inline bool parseOptions(int argc, char** argv, Options& options)
{
    for (int i = 1; i < argc; ++i) {
        const char* argument = argv[i];
        constexpr std::size_t kScreenshotPrefix = 13; // "--screenshot="
        if (std::strcmp(argument, "--screenshot") == 0 && i + 1 < argc) {
            options.screenshot = argv[++i];
        }
        else if (std::strncmp(argument, "--screenshot=", kScreenshotPrefix) == 0) {
            options.screenshot = argument + kScreenshotPrefix;
        }
        else if (std::strcmp(argument, "--theme") == 0 && i + 1 < argc) {
            options.theme = argv[++i];
        }
        else if (std::strncmp(argument, "--theme=", 8) == 0) {
            options.theme = argument + 8;
        }
        else if (std::strcmp(argument, "--frames") == 0 && i + 1 < argc) {
            options.frames = std::atoi(argv[++i]);
        }
        else if (std::strcmp(argument, "--size") == 0 && i + 1 < argc) {
            if (std::sscanf(argv[++i], "%dx%d", &options.width, &options.height) != 2) {
                std::fprintf(stderr, "invalid --size, expected WIDTHxHEIGHT\n");
                return false;
            }
        }
        else {
            std::fprintf(stderr, "unknown argument: %s\n", argument);
            return false;
        }
    }
    return true;
}

/**
 * Shared entry point for a fixed tree: `--screenshot <path>` renders headless and
 * exits, without arguments the example runs in a native BUI window.
 */
inline int runExample(WidgetSlot root, const std::string& title, int argc, char** argv)
{
    Options options;
    if (!parseOptions(argc, argv, options)) {
        return 2;
    }

    std::unique_ptr<Application> app = Application::create();
    if (!app) {
        std::fprintf(stderr, "no auralis backend registered\n");
        return 1;
    }
    app->setTitle(title).setSize(options.width, options.height);

    if (!options.screenshot.empty()) {
        if (!app->renderToPng(std::move(root), options.screenshot, options.frames)) {
            std::fprintf(stderr, "could not render %s\n", options.screenshot.c_str());
            return 1;
        }
        std::printf(
            "wrote %s (%dx%d, %d frames)\n", options.screenshot.c_str(), options.width, options.height, options.frames);
        return 0;
    }

    if (app->run(std::move(root)) != 0) {
        std::fprintf(stderr, "could not open a window\n");
        return 1;
    }
    return 0;
}

/**
 * Same, for a declarative builder. The application rebuilds and reconciles the
 * tree only when something reactive changed, so widget identity and state survive
 * across updates.
 */
inline int runExample(std::function<WidgetSlot()> builder,
                      const std::string& title,
                      int argc,
                      char** argv)
{
    Options options;
    if (!parseOptions(argc, argv, options)) {
        return 2;
    }

    std::unique_ptr<Application> app = Application::create();
    if (!app) {
        std::fprintf(stderr, "no auralis backend registered\n");
        return 1;
    }
    app->setTitle(title).setSize(options.width, options.height);

    if (!options.screenshot.empty()) {
        if (!app->renderToPng(builder, options.screenshot, options.frames)) {
            std::fprintf(stderr, "could not render %s\n", options.screenshot.c_str());
            return 1;
        }
        std::printf("wrote %s (%dx%d, %d frames)\n",
                    options.screenshot.c_str(),
                    options.width,
                    options.height,
                    options.frames);
        return 0;
    }

    if (app->run(std::move(builder)) != 0) {
        std::fprintf(stderr, "could not open a window\n");
        return 1;
    }
    return 0;
}

} // namespace auralis::examples
