// Phase 5: modern components, headless. No BUI/ImGui, no window.
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "auralis/auralis.hpp"
#include "support/MockRenderer.hpp"

using namespace auralis;
using auralis::test::Harness;

namespace {

Point center(const Rect& rect)
{
    return Point{rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f};
}

/** Injects typed text and paints one frame. */
void typeFrame(Harness& harness, Size viewport, const std::string& text)
{
    harness.input.beginFrame();
    harness.input.appendTextInput(text);
    harness.renderer.clear();
    harness.tree.layout(viewport);
    harness.tree.paint(harness.context);
}

/** Presses and releases `key`, one frame each. */
void keyFrame(Harness& harness, Size viewport, Key key)
{
    harness.input.beginFrame();
    harness.input.setKeyDown(static_cast<int>(key), true);
    harness.renderer.clear();
    harness.tree.layout(viewport);
    harness.tree.paint(harness.context);

    harness.input.beginFrame();
    harness.input.setKeyDown(static_cast<int>(key), false);
    harness.renderer.clear();
    harness.tree.layout(viewport);
    harness.tree.paint(harness.context);
}

/** Wheel event at `at`, then paints one frame. */
void scrollFrame(Harness& harness, Size viewport, Point at, float delta)
{
    harness.input.beginFrame();
    harness.input.setPointerPosition(at.x, at.y);
    harness.input.setScroll(0.0f, delta);
    harness.renderer.clear();
    harness.tree.layout(viewport);
    harness.tree.paint(harness.context);
}

/** Pointer move while the button stays down (slider drag). */
void dragFrame(Harness& harness, Size viewport, Point at)
{
    harness.input.beginFrame();
    harness.input.setPointerPosition(at.x, at.y);
    harness.renderer.clear();
    harness.tree.layout(viewport);
    harness.tree.paint(harness.context);
}

bool hasText(const auralis::test::MockRenderer& renderer, const std::string& text)
{
    return std::any_of(renderer.texts.begin(),
                       renderer.texts.end(),
                       [&text](const auralis::test::TextDraw& draw) { return draw.text == text; });
}

} // namespace

TEST(ModernComponents, StackPlacesPositionedChildrenAndPaintsInOrder)
{
    Harness harness(Stack({
                               Container(SizedBox(10, 10)).background(Color::Red),
                               Container(SizedBox(10, 10)).background(Color::Green),
                               Positioned(Container(SizedBox(10, 10)).background(Color::Blue), 10.0f, 20.0f),
                           })
                        .build());

    harness.frame(Size{200.0f, 200.0f});

    Widget* root = harness.tree.root();
    ASSERT_EQ(root->children().size(), 3u);

    // Non positioned children fill the stack.
    EXPECT_EQ(root->children()[0]->bounds(), (Rect{0.0f, 0.0f, 200.0f, 200.0f}));
    EXPECT_EQ(root->children()[1]->bounds(), (Rect{0.0f, 0.0f, 200.0f, 200.0f}));

    // The positioned child keeps its own size, offset from the stack origin.
    const Rect positioned = root->children()[2]->bounds();
    EXPECT_FLOAT_EQ(positioned.x, 10.0f);
    EXPECT_FLOAT_EQ(positioned.y, 20.0f);
    EXPECT_FLOAT_EQ(positioned.width, 10.0f);
    EXPECT_FLOAT_EQ(positioned.height, 10.0f);

    // Declaration order is paint order: the last child is drawn last (on top).
    ASSERT_EQ(harness.renderer.rects.size(), 3u);
    EXPECT_EQ(harness.renderer.rects[0].style.background, Color::Red);
    EXPECT_EQ(harness.renderer.rects[1].style.background, Color::Green);
    EXPECT_EQ(harness.renderer.rects[2].style.background, Color::Blue);
    EXPECT_EQ(harness.renderer.rects[2].rect, positioned);
}

TEST(ModernComponents, CardPadsAndSpacesItsColumn)
{
    Harness harness(Card({Text("Counter"), Text("0")}).padding(16.0f).spacing(8.0f).build());
    harness.frame(Size{400.0f, 300.0f});

    Widget* card = harness.tree.root();
    Widget* column = card->children().front();
    ASSERT_EQ(column->children().size(), 2u);

    // Content starts at the card padding and is separated by the card spacing.
    EXPECT_FLOAT_EQ(column->bounds().x, 16.0f);
    EXPECT_FLOAT_EQ(column->bounds().y, 16.0f);
    EXPECT_FLOAT_EQ(column->children()[0]->bounds().y, 16.0f);
    EXPECT_FLOAT_EQ(column->children()[1]->bounds().y,
                    column->children()[0]->bounds().bottom() + 8.0f);

    // The card paints a themed surface behind its content.
    ASSERT_FALSE(harness.renderer.rects.empty());
    EXPECT_EQ(harness.renderer.rects[0].style.background, Theme::light().surface);
    EXPECT_GT(harness.renderer.rects[0].style.borderRadius, 0.0f);
    EXPECT_TRUE(hasText(harness.renderer, "Counter"));
}

TEST(ModernComponents, ScaffoldBodyFillsEverythingBelowTheAppBar)
{
    Harness harness(Scaffold().appBar(AppBar("Dashboard")).body(Text("body")).build());
    harness.frame(Size{300.0f, 400.0f});

    Widget* root = harness.tree.root();
    ASSERT_EQ(root->children().size(), 2u);
    Widget* bar = root->children()[0];
    Widget* body = root->children()[1];

    EXPECT_FLOAT_EQ(bar->bounds().height, 56.0f);
    EXPECT_FLOAT_EQ(body->bounds().y, 56.0f);
    EXPECT_FLOAT_EQ(body->bounds().height, 344.0f);

    EXPECT_EQ(harness.renderer.rects[0].style.background, Theme::light().secondary);
    EXPECT_TRUE(hasText(harness.renderer, "Dashboard"));
}

TEST(ModernComponents, AppBarHeightAndActions)
{
    int clicks = 0;
    Harness harness(Scaffold()
                        .appBar(AppBar("Title")
                                    .height(72.0f)
                                    .actions({Button("Save").onClick([&clicks] { ++clicks; })}))
                        .body(Text("body"))
                        .build());
    harness.frame(Size{320.0f, 240.0f});

    Widget* bar = harness.tree.root()->children()[0];
    Widget* action = bar->children().front();
    EXPECT_FLOAT_EQ(bar->bounds().height, 72.0f);
    EXPECT_NEAR(action->bounds().right(), 320.0f - 16.0f, 0.001f);
    EXPECT_FLOAT_EQ(action->bounds().y + action->bounds().height * 0.5f, 36.0f);

    harness.click(center(action->bounds()));
    EXPECT_EQ(clicks, 1);
}

TEST(ModernComponents, TextFieldFocusesTypesAndSubmits)
{
    Property<std::string> text{""};
    std::string lastChange;
    std::string submitted;
    Harness harness(TextField()
                        .bind(text)
                        .placeholder("name")
                        .onChange([&lastChange](const std::string& value) { lastChange = value; })
                        .onSubmit([&submitted](const std::string& value) { submitted = value; })
                        .build());
    const Size viewport{240.0f, 60.0f};
    harness.frame(viewport);
    EXPECT_TRUE(hasText(harness.renderer, "name")); // placeholder while empty

    harness.click(Point{40.0f, 20.0f});
    EXPECT_EQ(harness.input.focused(), harness.tree.root()->id().value());

    typeFrame(harness, viewport, "Aur");
    EXPECT_EQ(text.get(), "Aur");
    EXPECT_EQ(lastChange, "Aur");

    keyFrame(harness, viewport, Key::Enter);
    EXPECT_EQ(submitted, "Aur");
}

TEST(ModernComponents, TextFieldBackspaceRespectsUtf8Boundaries)
{
    Property<std::string> text{"a\xC3\xA9"}; // "aé": the accented glyph is two bytes
    Harness harness(TextField().bind(text).build());
    const Size viewport{240.0f, 60.0f};
    harness.frame(viewport);
    harness.click(Point{40.0f, 20.0f});

    keyFrame(harness, viewport, Key::Backspace);
    EXPECT_EQ(text.get(), "a");

    keyFrame(harness, viewport, Key::Backspace);
    EXPECT_EQ(text.get(), "");
}

TEST(ModernComponents, TextFieldMovesTheCaretWithTheArrowKeys)
{
    Property<std::string> text{"abc"};
    Harness harness(TextField().bind(text).build());
    const Size viewport{240.0f, 60.0f};
    harness.frame(viewport);
    harness.click(Point{40.0f, 20.0f});

    // Focus puts the caret at the end; Left twice lands between 'a' and 'b'.
    keyFrame(harness, viewport, Key::Left);
    keyFrame(harness, viewport, Key::Left);
    typeFrame(harness, viewport, "X");
    EXPECT_EQ(text.get(), "aXbc");

    keyFrame(harness, viewport, Key::Home);
    typeFrame(harness, viewport, ">");
    EXPECT_EQ(text.get(), ">aXbc");

    keyFrame(harness, viewport, Key::End);
    keyFrame(harness, viewport, Key::Backspace);
    EXPECT_EQ(text.get(), ">aXb");
}

TEST(ModernComponents, TextFieldLosesFocusWhenClickedOutside)
{
    Harness harness(
        Column({TextField().text("first"), TextField().text("second")}).spacing(4.0f).build());
    const Size viewport{240.0f, 120.0f};
    harness.frame(viewport);

    Widget* first = harness.tree.root()->children()[0];
    Widget* second = harness.tree.root()->children()[1];

    harness.click(center(first->bounds()));
    EXPECT_EQ(harness.input.focused(), first->id().value());

    harness.click(center(second->bounds()));
    EXPECT_EQ(harness.input.focused(), second->id().value());

    // Outside every field.
    harness.click(Point{239.0f, 119.0f});
    EXPECT_EQ(harness.input.focused(), 0u);
}

TEST(ModernComponents, TextFieldFollowsTheBoundProperty)
{
    Property<std::string> text{"initial"};
    Harness harness(TextField().bind(text).build());
    const Size viewport{240.0f, 60.0f};
    harness.frame(viewport);

    text.set("from property");
    harness.frame(viewport);
    EXPECT_TRUE(hasText(harness.renderer, "from property"));
}

TEST(ModernComponents, TextFieldKeepsItsContentAcrossReconcile)
{
    Property<std::string> text{""};
    Harness harness(TextField().bind(text).build());
    const Size viewport{240.0f, 60.0f};
    harness.frame(viewport);
    harness.click(Point{40.0f, 20.0f});
    typeFrame(harness, viewport, "typed");

    const WidgetId before = harness.tree.root()->id();
    harness.tree.reconcile(TextField().bind(text).build());
    harness.frame(viewport);

    EXPECT_EQ(harness.tree.root()->id(), before);
    EXPECT_TRUE(hasText(harness.renderer, "typed"));
    EXPECT_EQ(harness.input.focused(), before.value()); // focus is runtime state too
}

TEST(ModernComponents, UnboundTextFieldKeepsItsTextAcrossReconcile)
{
    Harness harness(TextField().build());
    const Size viewport{240.0f, 60.0f};
    harness.frame(viewport);
    harness.click(Point{40.0f, 20.0f});
    typeFrame(harness, viewport, "local edit");

    // The rebuilt builder has no text: the typed value must survive.
    harness.tree.reconcile(TextField().build());
    harness.frame(viewport);
    EXPECT_TRUE(hasText(harness.renderer, "local edit"));
}

TEST(ModernComponents, UnboundCheckboxKeepsItsClickedStateAcrossReconcile)
{
    Harness harness(Checkbox("Enable").build());
    harness.frame(Size{200.0f, 40.0f});
    harness.click(Point{40.0f, 20.0f});

    harness.tree.reconcile(Checkbox("Enable").build());
    harness.frame(Size{200.0f, 40.0f});
    // Checked state adds the mark rectangles on top of the box.
    EXPECT_GT(harness.renderer.rects.size(), 1u);
}

TEST(ModernComponents, CheckboxTogglesAndSyncsTheProperty)
{
    Property<bool> enabled{false};
    int changes = 0;
    Harness harness(Checkbox("Enable")
                        .bind(enabled)
                        .onChange([&changes](bool value) { changes += value ? 1 : -1; })
                        .build());
    harness.frame(Size{200.0f, 40.0f});

    harness.click(Point{40.0f, 20.0f});
    EXPECT_TRUE(enabled.get());
    EXPECT_EQ(changes, 1);

    harness.click(Point{40.0f, 20.0f});
    EXPECT_FALSE(enabled.get());
    EXPECT_EQ(changes, 0);

    // Unchecked draws the empty box only, checked adds the mark.
    harness.frame(Size{200.0f, 40.0f});
    ASSERT_EQ(harness.renderer.rects.size(), 1u);
    EXPECT_FLOAT_EQ(harness.renderer.rects[0].rect.width, 18.0f);

    // A property change from the outside drives the widget.
    enabled.set(true);
    harness.frame(Size{200.0f, 40.0f});
    EXPECT_TRUE(hasText(harness.renderer, "Enable"));
    EXPECT_GT(harness.renderer.rects.size(), 1u);
}

TEST(ModernComponents, CheckboxIgnoresClicksWhenDisabled)
{
    Property<bool> enabled{false};
    Harness harness(Checkbox("Enable").bind(enabled).enabled(false).build());
    harness.frame(Size{200.0f, 40.0f});

    harness.click(Point{40.0f, 20.0f});
    EXPECT_FALSE(enabled.get());
}

TEST(ModernComponents, RadioButtonGroupWritesTheSelectedValue)
{
    Property<int> choice{0};
    Harness harness(Column({
                               RadioButton("First").bind(choice, 0),
                               RadioButton("Second").bind(choice, 1),
                               RadioButton("Third").bind(choice, 2),
                           })
                        .spacing(4.0f)
                        .build());
    harness.frame(Size{200.0f, 120.0f});

    const auto& rows = harness.tree.root()->children();
    ASSERT_EQ(rows.size(), 3u);

    harness.click(center(rows[1]->bounds()));
    EXPECT_EQ(choice.get(), 1);

    harness.click(center(rows[2]->bounds()));
    EXPECT_EQ(choice.get(), 2);

    harness.frame(Size{200.0f, 120.0f});
    EXPECT_TRUE(hasText(harness.renderer, "Third"));
}

TEST(ModernComponents, SliderClickAndDragUpdateTheValue)
{
    Property<float> level{0.5f};
    Harness harness(Slider(0.0f, 10.0f).bind(level).build());
    const Size viewport{200.0f, 40.0f};
    harness.frame(viewport);

    harness.click(Point{100.0f, 20.0f});
    EXPECT_NEAR(level.get(), 5.0f, 0.2f);

    harness.click(Point{200.0f, 20.0f});
    EXPECT_NEAR(level.get(), 10.0f, 0.001f); // clamped to max

    harness.click(Point{0.0f, 20.0f});
    EXPECT_NEAR(level.get(), 0.0f, 0.001f); // clamped to min

    harness.press(Point{20.0f, 20.0f});
    const float afterPress = level.get();
    dragFrame(harness, viewport, Point{160.0f, 20.0f});
    EXPECT_GT(level.get(), afterPress);
    harness.release(Point{160.0f, 20.0f});

    // Values written from the outside reach the widget.
    level.set(7.5f);
    harness.frame(viewport);
    ASSERT_FALSE(harness.renderer.rects.empty());
    EXPECT_NEAR(level.get(), 7.5f, 0.001f);
}

TEST(ModernComponents, ComboBoxExpandsAndSelectsAnItem)
{
    Property<int> index{0};
    Harness harness(ComboBox({"One", "Two", "Three"}).bind(index).build());
    const Size viewport{200.0f, 220.0f};
    harness.frame(viewport);

    Widget* box = harness.tree.root();
    EXPECT_TRUE(hasText(harness.renderer, "One"));
    EXPECT_FALSE(hasText(harness.renderer, "Two"));

    harness.click(Point{60.0f, 10.0f}); // the closed box
    EXPECT_TRUE(hasText(harness.renderer, "Two"));
    EXPECT_TRUE(hasText(harness.renderer, "Three"));

    // Click the second entry where it was actually painted.
    Point secondRow{};
    for (const auto& draw : harness.renderer.texts) {
        if (draw.text == "Two") {
            secondRow = center(draw.rect);
        }
    }
    EXPECT_GT(secondRow.y, box->bounds().bottom()); // it really is the popup list
    harness.click(secondRow);
    EXPECT_EQ(index.get(), 1);

    harness.frame(viewport);
    EXPECT_TRUE(hasText(harness.renderer, "Two"));
    EXPECT_FALSE(hasText(harness.renderer, "Three")); // collapsed again
}

TEST(ModernComponents, ScrollViewClipsAndScrollsWithinBounds)
{
    Harness harness(ScrollView(SizedBox(200, 600)).scrollSpeed(40.0f).build());
    const Size viewport{200.0f, 200.0f};
    harness.frame(viewport);

    Widget* content = harness.tree.root()->children().front();
    EXPECT_FLOAT_EQ(content->bounds().y, 0.0f);
    EXPECT_EQ(harness.renderer.clipPushCount, 1);
    EXPECT_EQ(harness.renderer.clipPopCount, 1);
    EXPECT_TRUE(harness.renderer.clipStack.empty()); // every push was matched by a pop

    scrollFrame(harness, viewport, Point{100.0f, 100.0f}, -1.0f);
    EXPECT_FLOAT_EQ(content->bounds().y, -40.0f);

    // Far beyond the end: clamped to contentHeight - viewportHeight.
    scrollFrame(harness, viewport, Point{100.0f, 100.0f}, -100.0f);
    EXPECT_FLOAT_EQ(content->bounds().y, -400.0f);

    // Scrolling back up is clamped at the top.
    scrollFrame(harness, viewport, Point{100.0f, 100.0f}, 100.0f);
    EXPECT_FLOAT_EQ(content->bounds().y, 0.0f);
}

TEST(ModernComponents, ScrollViewKeepsItsOffsetAcrossReconcile)
{
    Harness harness(ScrollView(SizedBox(200, 600)).build());
    const Size viewport{200.0f, 200.0f};
    harness.frame(viewport);
    scrollFrame(harness, viewport, Point{100.0f, 100.0f}, -100.0f);
    ASSERT_FLOAT_EQ(harness.tree.root()->children().front()->bounds().y, -400.0f);

    const WidgetId before = harness.tree.root()->id();
    harness.tree.reconcile(ScrollView(SizedBox(200, 600)).build());
    harness.frame(viewport);

    EXPECT_EQ(harness.tree.root()->id(), before); // same instance, same state
    EXPECT_FLOAT_EQ(harness.tree.root()->children().front()->bounds().y, -400.0f);
}

TEST(ModernComponents, ListViewOnlyBuildsTheVisibleWindow)
{
    std::vector<std::size_t> built;
    std::size_t itemCount = 10000;
    Harness harness(ListView(itemCount,
                             24.0f,
                             [&built](std::size_t index) {
                                 built.push_back(index);
                                 return Text("row " + std::to_string(index)).build();
                             })
                        .build());
    const Size viewport{300.0f, 200.0f};
    harness.frame(viewport);

    EXPECT_LT(built.size(), 30u);
    EXPECT_EQ(harness.renderer.texts.size(), built.size());
    EXPECT_EQ(built.front(), 0u);

    // Six rows down: the window moved with the offset, still only the visible slice.
    built.clear();
    scrollFrame(harness, viewport, Point{150.0f, 100.0f}, -6.0f);
    EXPECT_LT(built.size(), 30u);
    ASSERT_FALSE(built.empty());
    EXPECT_EQ(built.front(), 10u);
    EXPECT_LE(built.back(), 20u);
    EXPECT_EQ(harness.renderer.texts.size(), built.size());
}

TEST(ModernComponents, DialogShowsItsCardAndRunsTheActions)
{
    Property<bool> open{true};
    int confirmed = 0;
    int dismissed = 0;
    Harness harness(Dialog("Delete?", Text("This cannot be undone."))
                        .open(open)
                        .actions({Button("Confirm").onClick([&confirmed] { ++confirmed; })})
                        .onDismiss([&dismissed] { ++dismissed; })
                        .build());
    const Size viewport{400.0f, 300.0f};
    harness.frame(viewport);

    ASSERT_FALSE(harness.renderer.rects.empty());
    EXPECT_EQ(harness.renderer.rects.front().rect, (Rect{0.0f, 0.0f, 400.0f, 300.0f}));
    EXPECT_NEAR(harness.renderer.rects.front().style.background.a, 0.42f, 0.001f);
    EXPECT_TRUE(hasText(harness.renderer, "Delete?"));

    Widget* card = harness.tree.root()->children().at(0);
    Widget* column = card->children().at(0);
    Widget* actions = column->children().at(2);
    Widget* confirm = actions->children().at(0);

    harness.click(center(confirm->bounds()));
    EXPECT_EQ(confirmed, 1);
    EXPECT_EQ(dismissed, 0);
    EXPECT_TRUE(open.get());

    // Escape closes it and clears the bound property.
    keyFrame(harness, viewport, Key::Escape);
    EXPECT_EQ(dismissed, 1);
    EXPECT_FALSE(open.get());
    EXPECT_TRUE(harness.renderer.texts.empty()); // a closed dialog paints nothing
}

TEST(ModernComponents, DialogClosesOnBackdropClick)
{
    Property<bool> open{true};
    int dismissed = 0;
    Harness harness(
        Dialog("Title", Text("Body")).open(open).onDismiss([&dismissed] { ++dismissed; }).build());
    const Size viewport{400.0f, 300.0f};
    harness.frame(viewport);

    harness.click(Point{2.0f, 2.0f}); // backdrop, far away from the centered card
    EXPECT_EQ(dismissed, 1);
    EXPECT_FALSE(open.get());
}

TEST(ModernComponents, ClosedDialogTakesNoSpaceAndDoesNotPaint)
{
    Property<bool> open{false};
    Harness harness(Dialog("Title", Text("Body")).open(open).build());
    harness.frame(Size{400.0f, 300.0f});

    EXPECT_TRUE(harness.renderer.rects.empty());
    EXPECT_TRUE(harness.renderer.texts.empty());

    open.set(true);
    harness.frame(Size{400.0f, 300.0f});
    EXPECT_FALSE(harness.renderer.rects.empty());
    EXPECT_TRUE(hasText(harness.renderer, "Title"));
}

TEST(ModernComponents, PopupDrawsAtItsPositionAndDismisses)
{
    Property<bool> open{true};
    int dismissed = 0;
    Harness harness(Popup(Text("Popup body"))
                        .open(open)
                        .position(100.0f, 50.0f)
                        .onDismiss([&dismissed] { ++dismissed; })
                        .build());
    const Size viewport{400.0f, 300.0f};
    harness.frame(viewport);

    Widget* content = harness.tree.root()->children().front();
    EXPECT_FLOAT_EQ(content->bounds().x, 100.0f);
    EXPECT_FLOAT_EQ(content->bounds().y, 50.0f);
    ASSERT_EQ(harness.renderer.texts.size(), 1u);
    EXPECT_EQ(harness.renderer.texts.front().text, "Popup body");

    harness.click(Point{5.0f, 5.0f}); // outside
    EXPECT_EQ(dismissed, 1);
    EXPECT_FALSE(open.get());
    harness.frame(viewport);
    EXPECT_TRUE(harness.renderer.texts.empty());

    open.set(true);
    harness.frame(viewport);
    keyFrame(harness, viewport, Key::Escape);
    EXPECT_EQ(dismissed, 2);
    EXPECT_FALSE(open.get());
}
