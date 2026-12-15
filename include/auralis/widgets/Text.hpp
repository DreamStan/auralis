#pragma once

#include <functional>
#include <string>

#include "auralis/core/Widget.hpp"
#include "auralis/reactive/Binding.hpp"
#include "auralis/styling/TextStyle.hpp"
#include "auralis/widgets/BuilderBase.hpp"

namespace auralis {

/** Declarative text builder: `Text("Hi").fontSize(20).bold()`. */
class Text : public WidgetBuilder<Text> {
public:
    explicit Text(std::string text);
    /**
     * Text read from `provider` on every measure/paint, so state changes show up
     * without rebuilding the tree. The provider may be called more than once per
     * frame. Phase 3 will feed this from `Binding<std::string>`.
     */
    explicit Text(std::function<std::string()> textProvider);
    /**
     * Text driven by a reactive binding, e.g.
     * `Text(counter.binding().map([](int v) { return "Count: " + std::to_string(v); }))`.
     * The widget subscribes on build and unsubscribes when it is destroyed.
     */
    explicit Text(Binding<std::string> binding);

    Text& fontSize(float size);
    Text& bold();
    Text& weight(FontWeight fontWeight);
    Text& color(Color color);
    Text& align(TextAlign textAlign);
    Text& key(WidgetKey widgetKey);

    WidgetPtr build();

private:
    std::string text_;
    std::function<std::string()> textProvider_;
    Binding<std::string> binding_;
    TextStyle style_;
    /** False once `.color()` was called: the explicit color wins over the theme. */
    bool themeColor_ = true;
    WidgetKey key_;
};

} // namespace auralis
