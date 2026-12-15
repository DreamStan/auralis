// Auralis Phase 3: Property, Binding::map, Computed and bidirectional binding.
#include <algorithm>
#include <string>

#include "common/ExampleMain.hpp"

using namespace auralis;

namespace {

WidgetPtr infoRow(const std::string& label, Binding<std::string> value, const Theme& theme)
{
    return Row({
        Text(label).fontSize(13).color(theme.textSecondary),
        Spacer(),
        Text(std::move(value)).fontSize(15).bold(),
    });
}

Binding<std::string> money(Binding<double> value)
{
    return value.map([](double price) { return "$" + std::to_string(static_cast<int>(price)); });
}

Binding<std::string> number(Binding<int> value)
{
    return value.map([](int count) { return std::to_string(count); });
}

} // namespace

int main(int argc, char** argv)
{
    const Theme theme = Theme::light();

    Property<double> price{100.0};
    Property<int> quantity{2};

    // Both properties always hold the same value: changing it on either side
    // mirrors the other one immediately.
    Property<int> mirrored{quantity.get()};
    const Subscription link = quantity.bindBidirectional(mirrored);

    // A derived value: recomputed lazily when price or quantity changes, and
    // pushed to the text only when the rendered string really changed.
    const auto total = Computed<std::string>::create(
        [&] {
            const double value = price.get() * static_cast<double>(quantity.get());
            return "Total: $" + std::to_string(static_cast<int>(value));
        },
        {price.observable(), quantity.observable()});

    auto root = Center(Container(Column({
                                     Text("Reactive bindings").fontSize(24).bold(),
                                     Text("Property → Binding::map → Computed → bidirectional")
                                         .fontSize(13)
                                         .color(theme.textSecondary),

                                     infoRow("Price", money(price.binding()), theme),
                                     Row({
                                         Button("price -10").onClick([&price] {
                                             price.set(std::max(0.0, price.get() - 10.0));
                                         }),
                                         Button("price +10").onClick(
                                             [&price] { price = price.get() + 10.0; }),
                                     })
                                         .spacing(8)
                                         .justify(JustifyContent::End),

                                     infoRow("Quantity", number(quantity.binding()), theme),
                                     infoRow("Mirrored (bound)", number(mirrored.binding()), theme),
                                     Row({
                                         Button("qty +").onClick(
                                             [&quantity] { quantity = quantity.get() + 1; }),
                                         Button("qty -").onClick([&quantity] {
                                             quantity.set(std::max(0, quantity.get() - 1));
                                         }),
                                         Button("mirror +").onClick(
                                             [&mirrored] { mirrored = mirrored.get() + 1; }),
                                     })
                                         .spacing(8),

                                     Container(Text(total->binding()).fontSize(18).bold())
                                         .padding(EdgeInsets::symmetric(10.0f, 14.0f))
                                         .background(theme.surface)
                                         .borderRadius(8)
                                         .border(1.0f, theme.border),
                                 })
                                 .spacing(12))
                       .padding(28)
                       .background(theme.background)
                       .borderRadius(12)
                       .border(1.0f, theme.border));

    return examples::runExample(std::move(root), "Auralis — Reactive Binding", argc, argv);
}
