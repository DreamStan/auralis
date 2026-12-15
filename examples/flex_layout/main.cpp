// Auralis Phase 2: the flexbox engine driven through Row/Column, including
// wrap, shrink weighting and margins.
#include "common/ExampleMain.hpp"

using namespace auralis;

namespace {

WidgetPtr card(const std::string& title, const std::string& subtitle, float flex, const Theme& theme)
{
    return Expanded(Container(Column({
                                  Text(title).fontSize(15).bold(),
                                  Text(subtitle).fontSize(12).color(theme.textSecondary),
                              })
                                  .spacing(6))
                           .padding(14)
                           .background(theme.surface)
                           .borderRadius(8)
                           .border(1.0f, theme.border),
                    flex);
}

WidgetPtr tag(const std::string& label, const Theme& theme)
{
    return Container(Text(label).fontSize(12))
        .padding(EdgeInsets::symmetric(4.0f, 10.0f))
        .background(theme.surface)
        .borderRadius(999.0f)
        .border(1.0f, theme.border);
}

} // namespace

int main(int argc, char** argv)
{
    const Theme theme = Theme::light();

    auto root = Column({
                    Text("Flexbox layout").fontSize(24).bold(),
                    Text("Row / Column / grow / shrink / basis / wrap / margin")
                        .fontSize(13)
                        .color(theme.textSecondary),
                    Row({
                        card("grow 1", "flex 1", 1.0f, theme),
                        card("grow 2", "flex 2", 2.0f, theme),
                        card("grow 1", "flex 1", 1.0f, theme),
                    })
                        .spacing(12)
                        .align(AlignItems::Stretch),

                    // FlexWrap: the tags flow onto as many lines as needed, and
                    // the line gap is the same as the item gap.
                    Text("wrap + gap").fontSize(13).bold(),
                    Row({
                        tag("flex direction", theme),
                        tag("flex basis", theme),
                        tag("flex grow", theme),
                        tag("flex shrink", theme),
                        tag("min / max constraints", theme),
                        tag("justify content", theme),
                        tag("align items", theme),
                        tag("align self", theme),
                        tag("wrap", theme),
                        tag("wrap reverse", theme),
                        tag("gap", theme),
                        tag("margin", theme),
                        tag("padding", theme),
                        tag("percentage sizing", theme),
                        tag("nested flex", theme),
                        tag("overflow", theme),
                    })
                        .wrap(FlexWrap::Wrap)
                        .spacing(6),

                    // FlexShrink: the first card refuses to shrink, the others
                    // give up space in proportion to their size.
                    Text("shrink weighting").fontSize(13).bold(),
                    Row({
                        Container(Text("shrink 0 (no give)").fontSize(12))
                            .width(Dimension::px(320.0f))
                            .padding(10)
                            .background(theme.surface)
                            .borderRadius(6)
                            .flexShrink(0.0f),
                        Container(Text("shrink 1").fontSize(12))
                            .width(Dimension::px(320.0f))
                            .padding(10)
                            .background(theme.surface)
                            .borderRadius(6)
                            .flexShrink(1.0f),
                        Container(Text("shrink 3").fontSize(12))
                            .width(Dimension::px(320.0f))
                            .padding(10)
                            .background(theme.surface)
                            .borderRadius(6)
                            .flexShrink(3.0f),
                        Container(Text("auto").fontSize(12))
                            .width(Dimension::px(320.0f))
                            .padding(10)
                            .background(theme.surface)
                            .borderRadius(6),
                    })
                        .spacing(8),

                    // Margin: each box reserves its own space on all four sides.
                    Text("margin").fontSize(13).bold(),
                    Row({
                        Container(Text("m 0").fontSize(12))
                            .padding(8)
                            .background(theme.surface)
                            .borderRadius(6)
                            .margin(EdgeInsets::only(0.0f, 0.0f, 12.0f, 0.0f)),
                        Container(Text("m 1").fontSize(12))
                            .padding(8)
                            .background(theme.surface)
                            .borderRadius(6)
                            .margin(EdgeInsets::only(4.0f, 0.0f, 8.0f, 12.0f)),
                        Container(Text("m 2").fontSize(12))
                            .padding(8)
                            .background(theme.surface)
                            .borderRadius(6)
                            .margin(EdgeInsets::only(8.0f, 0.0f, 4.0f, 12.0f)),
                    }),

                    Expanded(Container(Center(Text("Expanded fills the remaining height").fontSize(14)))
                                 .background(theme.surface)
                                 .borderRadius(8)
                                 .border(1.0f, theme.border)),
                })
                    .padding(20)
                    .spacing(16);

    return examples::runExample(std::move(root), "Auralis — Flex Layout", argc, argv);
}
