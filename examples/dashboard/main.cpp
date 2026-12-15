// Auralis dashboard example with a live
// theme switch, reactive state, a Computed summary and a virtualized activity log.
#include <string>
#include <utility>
#include <vector>

#include "common/ExampleMain.hpp"

using namespace auralis;

namespace {

Theme themeByName(const std::string& name)
{
    if (name == "dark") {
        return Theme::dark();
    }
    if (name == "material-light") {
        return Theme::materialLight();
    }
    if (name == "material-dark") {
        return Theme::materialDark();
    }
    if (name == "fluent-light") {
        return Theme::fluentLight();
    }
    if (name == "fluent-dark") {
        return Theme::fluentDark();
    }
    return Theme::light();
}

std::string presetName(const Theme& theme)
{
    if (theme == Theme::dark()) {
        return "dark";
    }
    if (theme == Theme::materialLight()) {
        return "material-light";
    }
    if (theme == Theme::materialDark()) {
        return "material-dark";
    }
    if (theme == Theme::fluentLight()) {
        return "fluent-light";
    }
    if (theme == Theme::fluentDark()) {
        return "fluent-dark";
    }
    return "light";
}

} // namespace

int main(int argc, char** argv)
{
    examples::Options options;
    if (!examples::parseOptions(argc, argv, options)) {
        return 2;
    }

    Property<Theme> theme{themeByName(options.theme)};
    Property<int> counter{0};
    Property<std::string> username{"Auralis User"};
    Property<bool> notifications{true};
    Property<bool> compact{false};
    Property<float> progress{0.35f};
    Property<bool> dialogOpen{false};
    Property<bool> popupOpen{false};

    // Derived summary: recomputed lazily from three dependencies, never polled.
    const auto summary = Computed<std::string>::create(
        [&counter, &username, &notifications] {
            return username.get() + " · " + std::to_string(counter.get()) + " clicks · notifications " +
                   (notifications.get() ? "on" : "off");
        },
        {username.observable(), counter.observable(), notifications.observable()});
    const Binding<std::string> summaryBinding{summary};

    auto builder = [&]() -> WidgetSlot {
        const Theme& tokens = theme.get();
        const Typography& type = tokens.typography;

        auto presetButton = [&theme](std::string label, Theme preset) {
            return Button(std::move(label)).onClick([&theme, preset] { theme.set(preset); });
        };

        Card counterCard({
            Text("Counter").fontSize(type.heading).bold(),
            Text(counter.binding().map([](int value) { return std::to_string(value); }))
                .fontSize(type.display)
                .bold(),
            Text("reactive Property<int> + Button").fontSize(type.caption).color(tokens.textSecondary),
            Row({
                Button("-1").onClick([&counter] { counter = counter.get() - 1; }),
                Button("Reset").onClick([&counter] { counter.set(0); }),
                Button("+1").onClick([&counter] { counter = counter.get() + 1; }),
            })
                .spacing(tokens.spacing)
                .wrap(FlexWrap::Wrap),
        });

        Card userCard({
            Text("User").fontSize(type.heading).bold(),
            TextField().bind(username).placeholder("Your name"),
            Text("two way Property<std::string> binding").fontSize(type.caption).color(tokens.textSecondary),
            Text(summaryBinding).fontSize(type.caption).color(tokens.textSecondary),
        });

        Card settingsCard({
            Text("Settings").fontSize(type.heading).bold(),
            Checkbox("Email notifications").bind(notifications),
            Checkbox("Compact layout").bind(compact),
            Text("Progress").fontSize(type.caption).color(tokens.textSecondary),
            Slider(0.0f, 1.0f).bind(progress),
            Text(progress.binding().map([](float value) {
                     return std::to_string(static_cast<int>(value * 100.0f)) + "%";
                 }))
                .fontSize(type.caption)
                .color(tokens.textSecondary),
        });

        // Virtualized log: only the rows inside the viewport are ever built.
        Card logCard({
            Text("Activity log").fontSize(type.heading).bold(),
            Text("1,000 entries, virtualized ListView")
                .fontSize(type.caption)
                .color(tokens.textSecondary),
            Expanded(ListView(1000,
                              26.0f,
                              [&counter, &theme](std::size_t index) {
                                  const Theme& rowTokens = theme.get();
                                  return Container(Row({
                                                               Text("event #" + std::to_string(index))
                                                                   .fontSize(rowTokens.typography.caption),
                                                               Spacer(),
                                                               Text("counter " + std::to_string(counter.get()))
                                                                   .fontSize(rowTokens.typography.caption)
                                                                   .color(rowTokens.textSecondary),
                                                           }))
                                      .padding(EdgeInsets::symmetric(4.0f, 10.0f))
                                      .background(index % 2 == 0 ? rowTokens.surfaceVariant : Color::Transparent)
                                      .build();
                              })
                           .build()),
        });

        WidgetPtr page =
            Scaffold()
                .appBar(AppBar("Auralis Dashboard")
                            .height(56.0f)
                            .actions({Button("Dialog").onClick([&dialogOpen] { dialogOpen = true; }),
                                      Button("Popup").onClick([&popupOpen] { popupOpen = true; })}))
                .body(Padding(
                    Column({
                        Row({
                            Text("Dashboard").fontSize(type.display).bold(),
                            Spacer(),
                            Text(theme.binding().map([](const Theme& value) {
                                     return "theme: " + presetName(value);
                                 }))
                                .fontSize(type.caption)
                                .color(tokens.textSecondary),
                        })
                            .align(AlignItems::Center)
                            .flexShrink(0.0f),
                        Row({
                            Text("Theme").fontSize(type.body).color(tokens.textSecondary),
                            presetButton("Light", Theme::light()),
                            presetButton("Dark", Theme::dark()),
                            presetButton("Material Light", Theme::materialLight()),
                            presetButton("Material Dark", Theme::materialDark()),
                            presetButton("Fluent Light", Theme::fluentLight()),
                            presetButton("Fluent Dark", Theme::fluentDark()),
                        })
                            .spacing(tokens.spacing)
                            .align(AlignItems::Center)
                            .wrap(FlexWrap::Wrap)
                            .flexShrink(0.0f),
                        Row({
                            // Equal thirds: grow with a zero basis distributes the row evenly.
                            Expanded(WidgetSlot(counterCard.build())).flexBasis(0.0f),
                            Expanded(WidgetSlot(userCard.build())).flexBasis(0.0f),
                            Expanded(WidgetSlot(settingsCard.build())).flexBasis(0.0f),
                        })
                            .spacing(16.0f)
                            .align(AlignItems::Stretch)
                            .flexShrink(0.0f),
                        Expanded(WidgetSlot(logCard.build())),
                    })
                        .spacing(16.0f),
                    EdgeInsets::all(20.0f)))
                .build();

        WidgetPtr dialog =
            Dialog("Confirm reset",
                   Text("Reset the counter to zero? The activity log is not affected.")
                       .fontSize(type.caption)
                       .color(tokens.textSecondary))
                .open(dialogOpen)
                .actions({Button("Cancel").onClick([&dialogOpen] { dialogOpen = false; }),
                          Button("Reset").onClick([&counter, &dialogOpen] {
                              counter.set(0);
                              dialogOpen = false;
                          })})
                .onDismiss([&dialogOpen] { dialogOpen = false; })
                .build();

        WidgetPtr popup = Popup(Card({
                                   Text("Popup").fontSize(type.heading).bold(),
                                   Text("Anchored overlay, closed by Escape or a click outside.")
                                       .fontSize(type.caption)
                                       .color(tokens.textSecondary),
                               })
                                   .padding(14.0f))
                              .open(popupOpen)
                              .position(320.0f, 140.0f)
                              .onDismiss([&popupOpen] { popupOpen = false; })
                              .build();

        // The provider scopes the theme to the whole page; the container paints the
        // page background, so switching presets recolors the entire window.
        return ThemeProvider(theme,
                             Container(Stack({
                                                   WidgetSlot{std::move(page)},
                                                   WidgetSlot{std::move(dialog)},
                                                   WidgetSlot{std::move(popup)},
                                               }))
                                 .background(tokens.background));
    };

    const int exitCode = examples::runExample(builder, "Auralis — Dashboard", argc, argv);
    std::printf("counter: %d, user: %s, theme: %s\n",
                counter.get(),
                username.get().c_str(),
                presetName(theme.get()).c_str());
    return exitCode;
}
