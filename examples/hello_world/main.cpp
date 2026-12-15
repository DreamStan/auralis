// Auralis Phase 1: Center + Column + Text + Container.
#include "common/ExampleMain.hpp"

using namespace auralis;

int main(int argc, char** argv)
{
    const Theme theme = Theme::light();

    auto root = Center(Container(Column({
                                     Text("Welcome to Auralis").fontSize(28).bold(),
                                     Text("A declarative C++20 UI framework")
                                         .fontSize(15)
                                         .color(theme.textSecondary),
                                     Container(SizedBox(Dimension::autoValue(), 4.0f))
                                         .background(theme.primary)
                                         .borderRadius(2.0f),
                                     Text("Center > Container > Column")
                                         .fontSize(13)
                                         .color(theme.textSecondary)
                                 })
                                 .spacing(14))
                       .padding(28)
                       .background(theme.surface)
                       .borderRadius(12)
                       .border(1.0f, theme.border));

    return examples::runExample(std::move(root), "Auralis — Hello World", argc, argv);
}
