// Auralis Phase 3: a counter driven by Property / Binding instead of a raw int.
#include "common/ExampleMain.hpp"

using namespace auralis;

int main(int argc, char** argv)
{
    const Theme theme = Theme::light();
    Property<int> counter{0};

    auto root = Center(Container(Column({
                                     Text("Counter").fontSize(24).bold(),
                                     Text(counter.binding().map([](int value) {
                                              return "Count: " + std::to_string(value);
                                          }))
                                         .fontSize(18)
                                         .color(theme.textSecondary),
                                     Text(counter.binding().map([](int value) {
                                              return std::string{value % 2 == 0 ? "even" : "odd"};
                                          }))
                                         .fontSize(13)
                                         .color(theme.textSecondary),
                                     Row({
                                         Button("Increment").onClick([&counter] {
                                             counter = counter.get() + 1;
                                         }),
                                         Button("Reset").onClick([&counter] { counter.set(0); }),
                                     })
                                         .spacing(10)
                                         .justify(JustifyContent::Center),
                                 })
                                 .spacing(16))
                       .padding(28)
                       .background(theme.surface)
                       .borderRadius(12)
                       .border(1.0f, theme.border));

    const int exitCode = examples::runExample(std::move(root), "Auralis — Counter", argc, argv);
    std::printf("final count: %d\n", counter.get());
    return exitCode;
}
