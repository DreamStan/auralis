// Auralis Phase 4: conditional widgets, a keyed list that is reordered and
// resized, and stable widget identity across all of it.
//
// Every row prints its own WidgetId and how often that instance was reconciled:
// after a reverse or an insert the ids stay with their item (the instances are
// reused) and only the reuse counter grows.
#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "common/ExampleMain.hpp"

using namespace auralis;

namespace {

/**
 * Row label that keeps runtime state across reconciliation: the id and the
 * update counter belong to the instance, the label is the declarative prop.
 */
class ItemLabel final : public Widget {
public:
    explicit ItemLabel(std::string label, TextStyle style)
        : label_(std::move(label)), style_(style)
    {
    }

    void updateProps(Widget& incoming) override
    {
        Widget::updateProps(incoming);
        auto& next = static_cast<ItemLabel&>(incoming);
        label_ = std::move(next.label_);
        style_ = next.style_;
        // id() and reuses_ are runtime state and are intentionally kept: the
        // counter only grows when this very instance is reconciled again.
        ++reuses_;
    }

    Size measure(const Constraints& constraints) override
    {
        return constraints.constrain(TextMetrics::measure(text(), style_));
    }

    void arrange(const Rect& bounds) override { setBounds(bounds); }

    void paint(RenderContext& context) override
    {
        context.renderer().drawText(bounds(), text(), style_);
    }

private:
    std::string text() const
    {
        return label_ + "   id " + std::to_string(id().value()) + "   reuses " +
               std::to_string(reuses_);
    }

    std::string label_;
    TextStyle style_;
    int reuses_ = 0;
};

WidgetPtr itemRow(int index, const TextStyle& style, const Theme& theme)
{
    std::vector<WidgetSlot> columns;
    columns.push_back(Text("item " + std::to_string(index)).fontSize(13).color(theme.textSecondary));
    columns.push_back(SizedBox(12, 0));
    columns.push_back(WidgetSlot{std::make_unique<ItemLabel>("row payload", style)});

    return Container(Row(std::move(columns)))
        .padding(EdgeInsets::symmetric(6.0f, 10.0f))
        .background(theme.surface)
        .borderRadius(6)
        .margin(EdgeInsets::only(0.0f, 0.0f, 6.0f, 0.0f))
        .key(WidgetKey{std::string_view{"item." + std::to_string(index)}});
}

} // namespace

int main(int argc, char** argv)
{
    const Theme theme = Theme::light();
    TextStyle itemStyle;
    itemStyle.fontSize = 13.0f;
    itemStyle.fontWeight = FontWeight::Bold;

    Property<bool> showDetails{true};
    Property<int> itemCount{3};
    Property<bool> reversed{false};

    auto builder = [&]() -> WidgetSlot {
        const int count = std::max(0, itemCount.get());
        const bool reverse = reversed.get();

        std::vector<WidgetSlot> rows;
        rows.reserve(static_cast<std::size_t>(count));
        for (int slot = 0; slot < count; ++slot) {
            const int index = reverse ? count - 1 - slot : slot;
            rows.push_back(itemRow(index, itemStyle, theme));
        }

        std::vector<WidgetSlot> page;
        page.push_back(Text("Dynamic UI").fontSize(24).bold());
        page.push_back(Text("conditional widgets + keyed list reconciliation")
                           .fontSize(13)
                           .color(theme.textSecondary));
        page.push_back(Row({
                            Button("toggle details").onClick([&showDetails] {
                                showDetails = !showDetails.get();
                            }),
                            Button("add item").onClick([&itemCount] { itemCount = itemCount.get() + 1; }),
                            Button("remove item").onClick(
                                [&itemCount] { itemCount.set(std::max(0, itemCount.get() - 1)); }),
                            Button("reverse").onClick([&reversed] { reversed = !reversed.get(); }),
                        })
                            .spacing(8)
                            .wrap(FlexWrap::Wrap));

        if (showDetails.get()) {
            page.push_back(Container(Column({
                                         Text("Details panel").fontSize(15).bold(),
                                         Text("mounted only while the toggle is on; the list below "
                                              "keeps its widget instances")
                                             .fontSize(12)
                                             .color(theme.textSecondary),
                                     })
                                         .spacing(4))
                               .padding(12)
                               .background(theme.surface)
                               .borderRadius(8)
                               .border(1.0f, theme.border)
                               .key("details"));
        }

        page.push_back(Text("order: " + std::string{reverse ? "reversed" : "natural"} + "   items: " +
                            std::to_string(count))
                           .fontSize(13)
                           .bold());
        page.push_back(Column(std::move(rows)));

        return Column(std::move(page)).spacing(12).padding(20);
    };

    return examples::runExample(builder, "Auralis — Dynamic UI", argc, argv);
}
