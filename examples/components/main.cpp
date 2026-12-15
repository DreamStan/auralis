// Auralis Phase 5: the modern component library on one page — Scaffold + AppBar,
// cards with a form, a 1,000 row virtualized list, a dialog and a popup.
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "common/ExampleMain.hpp"

using namespace auralis;

int main(int argc, char** argv)
{
    const Theme theme = Theme::light();

    Property<int> counter{0};
    Property<std::string> username{"Auralis User"};
    Property<bool> notifications{true};
    Property<bool> autoSave{false};
    Property<int> plan{1};
    Property<int> priority{1};
    Property<float> volume{0.4f};
    Property<bool> dialogOpen{false};
    Property<bool> popupOpen{false};

    const std::vector<std::string> plans{"Free", "Team", "Enterprise"};

    auto builder = [&]() -> WidgetSlot {
        // --- Form cards ----------------------------------------------------
        Card profileCard({
            Text("Profile").fontSize(16).bold(),
            Text("Text field with two way property binding").fontSize(12).color(theme.textSecondary),
            TextField().bind(username).placeholder("Your name"),
            Text(username.binding().map([](const std::string& value) { return "Hello, " + value; }))
                .fontSize(12)
                .color(theme.textSecondary),
            Checkbox("Email notifications").bind(notifications),
            Checkbox("Auto save").bind(autoSave),
        });

        Card selectionCard({
            Text("Selection").fontSize(16).bold(),
            Text("Combo box, radio group and slider").fontSize(12).color(theme.textSecondary),
            ComboBox(plans).bind(plan),
            Row({
                RadioButton("Low").bind(priority, 0),
                RadioButton("Normal").bind(priority, 1),
                RadioButton("High").bind(priority, 2),
            })
                .spacing(12),
            Row({
                Text("Volume").fontSize(12).color(theme.textSecondary),
                Expanded(Slider(0.0f, 1.0f).bind(volume)),
                Text(volume.binding().map([](float value) {
                         return std::to_string(static_cast<int>(value * 100.0f)) + "%";
                     }))
                    .fontSize(12)
                    .color(theme.textSecondary),
            })
                .spacing(10)
                .align(AlignItems::Center),
        });

        Card actionsCard({
            Text("Actions").fontSize(16).bold(),
            Text(notifications.binding().map([](bool value) {
                     return std::string{"notifications: "} + (value ? "on" : "off");
                 }))
                .fontSize(12)
                .color(theme.textSecondary),
            Text(counter.binding().map([](int value) {
                     return "counter: " + std::to_string(value);
                 }))
                .fontSize(12)
                .color(theme.textSecondary),
            Row({
                Button("Increment").onClick([&counter] { counter = counter.get() + 1; }),
                Button("Reset").onClick([&counter] { counter.set(0); }),
            })
                .spacing(8)
                .wrap(FlexWrap::Wrap),
            Row({
                Button("Open dialog").onClick([&dialogOpen] { dialogOpen = true; }),
                Button("Open popup").onClick([&popupOpen] { popupOpen = true; }),
            })
                .spacing(8)
                .wrap(FlexWrap::Wrap),
        });

        // --- Virtualized list ----------------------------------------------
        auto list = SizedBox(Dimension::autoValue(),
                             200.0f,
                             ListView(1000,
                                      26.0f,
                                      [&theme](std::size_t index) {
                                          return Container(Row({
                                                                Text("row " + std::to_string(index))
                                                                    .fontSize(12),
                                                                Spacer(),
                                                                Text(index % 2 == 0 ? "even" : "odd")
                                                                    .fontSize(12)
                                                                    .color(theme.textSecondary),
                                                            }))
                                              .padding(EdgeInsets::symmetric(4.0f, 10.0f))
                                              .background(index % 2 == 0 ? theme.surface : Color::White)
                                              .build();
                                      })
                                 .build());

        Card listCard({
            Text("Virtualized list").fontSize(16).bold(),
            Text("1,000 rows, only the visible ones are built and painted")
                .fontSize(12)
                .color(theme.textSecondary),
            WidgetSlot{std::move(list)},
        });

        WidgetPtr page = Scaffold()
                             .appBar(AppBar("Auralis Components")
                                         .actions({Button("Dialog").onClick([&dialogOpen] { dialogOpen = true; }),
                                                   Button("Popup").onClick([&popupOpen] { popupOpen = true; })}))
                             .body(Column({
                                       Expanded(ScrollView(Column({
                                                                Row({
                                                                    Expanded(WidgetSlot(profileCard.build())),
                                                                    Expanded(WidgetSlot(selectionCard.build())),
                                                                })
                                                                    .spacing(16),
                                                                Row({
                                                                    Expanded(WidgetSlot(actionsCard.build())),
                                                                    Expanded(WidgetSlot(listCard.build())),
                                                                })
                                                                    .spacing(16),
                                                            })
                                                                .spacing(16))
                                                        .scrollSpeed(40.0f)),
                                       Text("Phase 5 — Stack, Card, Scaffold, TextField, Checkbox, RadioButton, "
                                            "Slider, ComboBox, ScrollView, ListView, Dialog, Popup")
                                           .fontSize(11)
                                           .color(theme.textSecondary),
                                   })
                                       .spacing(10)
                                       .padding(20))
                             .build();

        WidgetPtr dialog =
            Dialog("Confirm action",
                   Column({
                       Text("This demonstrates a modal overlay with its own action row.")
                           .fontSize(12)
                           .color(theme.textSecondary),
                       Text(counter.binding().map([](int value) {
                                return "counter: " + std::to_string(value);
                            }))
                           .fontSize(12),
                   })
                       .spacing(8))
                .open(dialogOpen)
                .actions({Button("Cancel").onClick([&dialogOpen] { dialogOpen = false; }),
                          Button("Confirm").onClick([&counter, &dialogOpen] {
                              counter = counter.get() + 1;
                              dialogOpen = false;
                          })})
                .onDismiss([&dialogOpen] { dialogOpen = false; })
                .build();

        WidgetPtr popup = Popup(Card({
                                   Text("Popup").fontSize(14).bold(),
                                   Text("Anchored overlay, closes on Escape or an outside click.")
                                       .fontSize(12)
                                       .color(theme.textSecondary),
                               })
                                   .padding(12))
                              .open(popupOpen)
                              .position(300.0f, 120.0f)
                              .onDismiss([&popupOpen] { popupOpen = false; })
                              .build();

        // Dialogs and popups are overlays: the stack paints the page first and
        // gives both of them the whole viewport to draw on.
        return Stack({WidgetSlot{std::move(page)}, WidgetSlot{std::move(dialog)}, WidgetSlot{std::move(popup)}});
    };

    const int exitCode = examples::runExample(builder, "Auralis — Components", argc, argv);
    std::printf("counter: %d, name: %s, plan: %d\n", counter.get(), username.get().c_str(), plan.get());
    return exitCode;
}
