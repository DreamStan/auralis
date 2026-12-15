#include <gtest/gtest.h>

#include "auralis/auralis.hpp"
#include "support/MockRenderer.hpp"

using namespace auralis;
using auralis::test::Harness;

namespace {

const std::vector<Widget*>& children(const Harness& harness)
{
    return harness.tree.root()->children();
}

} // namespace

TEST(FlexLayout, RowPlacesChildrenLeftToRight)
{
    Harness harness(Row({SizedBox(40, 20), SizedBox(60, 30)}));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    ASSERT_EQ(kids.size(), 2u);
    EXPECT_FLOAT_EQ(kids[0]->bounds().x, 0.0f);
    EXPECT_FLOAT_EQ(kids[0]->bounds().width, 40.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 40.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().width, 60.0f);
}

TEST(FlexLayout, RowAppliesSpacing)
{
    Harness harness(Row({SizedBox(40, 20), SizedBox(60, 30)}).spacing(10.0f));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().x, 0.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 50.0f);
}

TEST(FlexLayout, RowAppliesPadding)
{
    Harness harness(Row({SizedBox(40, 20), SizedBox(60, 30)}).padding(EdgeInsets::all(8.0f)));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().x, 8.0f);
    EXPECT_FLOAT_EQ(kids[0]->bounds().y, 8.0f);
    EXPECT_FLOAT_EQ(kids[0]->bounds().height, 84.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 48.0f);
}

TEST(FlexLayout, ExpandedTakesRemainingSpace)
{
    Harness harness(Row({SizedBox(40, 20), Expanded(SizedBox(0, 0))}));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 40.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().width, 260.0f);
}

TEST(FlexLayout, SpacerTakesRemainingSpace)
{
    Harness harness(Row({SizedBox(50, 10), Spacer(), SizedBox(50, 10)}));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 50.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().width, 200.0f);
    EXPECT_FLOAT_EQ(kids[2]->bounds().x, 250.0f);
}

TEST(FlexLayout, GrowIsProportional)
{
    Harness harness(Row({Spacer(1.0f), Spacer(3.0f)}));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().width, 75.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().width, 225.0f);
}

TEST(FlexLayout, RowWithoutGrowKeepsContentWidth)
{
    Harness harness(Row({Text("AAAA")}));

    harness.frame(Size{400.0f, 100.0f});

    EXPECT_FLOAT_EQ(harness.tree.root()->children().front()->bounds().width, 4.0f * 14.0f * 0.55f);
}

TEST(FlexLayout, JustifyCenter)
{
    Harness harness(Row({SizedBox(50, 10), SizedBox(50, 10)}).justify(JustifyContent::Center));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().x, 100.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 150.0f);
}

TEST(FlexLayout, JustifyEnd)
{
    Harness harness(Row({SizedBox(50, 10), SizedBox(50, 10)}).justify(JustifyContent::End));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().x, 200.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 250.0f);
}

TEST(FlexLayout, JustifySpaceBetween)
{
    Harness harness(Row({SizedBox(50, 10), SizedBox(50, 10)}).justify(JustifyContent::SpaceBetween));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().x, 0.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 250.0f);
}

TEST(FlexLayout, JustifySpaceEvenly)
{
    Harness harness(Row({SizedBox(50, 10), SizedBox(50, 10)}).justify(JustifyContent::SpaceEvenly));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    const float expectedGap = 200.0f / 3.0f;
    EXPECT_FLOAT_EQ(kids[0]->bounds().x, expectedGap);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, expectedGap * 2.0f + 50.0f);
}

TEST(FlexLayout, CrossAxisCenter)
{
    Harness harness(
        Row({SizedBox(40, 20), SizedBox(40, 40)}).align(AlignItems::Center));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().y, 40.0f);
    EXPECT_FLOAT_EQ(kids[0]->bounds().height, 20.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().y, 30.0f);
}

TEST(FlexLayout, CrossAxisStretchIsDefault)
{
    Harness harness(Row({SizedBox(40, 20), SizedBox(60, 30)}));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().height, 100.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().height, 100.0f);
}

TEST(FlexLayout, AlignSelfOverridesContainerAlignment)
{
    FlexStyle style;
    style.alignSelf = AlignSelf::End;
    WidgetPtr box = SizedBox(40, 20);
    box->setFlexStyle(style);

    Harness harness(Row({std::move(box)}).align(AlignItems::Start).build());

    harness.frame(Size{300.0f, 100.0f});

    EXPECT_FLOAT_EQ(children(harness)[0]->bounds().y, 80.0f);
}

TEST(FlexLayout, ColumnStacksTopToBottom)
{
    Harness harness(Column({SizedBox(10, 20), SizedBox(10, 30)}).spacing(5.0f));

    harness.frame(Size{100.0f, 200.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().y, 0.0f);
    EXPECT_FLOAT_EQ(kids[0]->bounds().height, 20.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().y, 25.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().height, 30.0f);
}

TEST(FlexLayout, ColumnExpandedTakesRemainingHeight)
{
    Harness harness(Column({SizedBox(10, 20), Expanded(SizedBox(0, 0))}));

    harness.frame(Size{100.0f, 200.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[1]->bounds().y, 20.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().height, 180.0f);
}

TEST(FlexLayout, ColumnPaddingAndJustify)
{
    Harness harness(Column({SizedBox(10, 20), SizedBox(10, 20)})
                        .padding(10.0f)
                        .justify(JustifyContent::Center));

    harness.frame(Size{100.0f, 200.0f});

    const auto& kids = children(harness);
    // inner height 180, content 40, free 140 -> cursor 70
    EXPECT_FLOAT_EQ(kids[0]->bounds().y, 80.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().y, 100.0f);
}

TEST(FlexLayout, NestedFlexContainer)
{
    Harness harness(Column({Row({SizedBox(10, 10), SizedBox(10, 10)}).spacing(5.0f)}));

    harness.frame(Size{100.0f, 100.0f});

    const auto& row = children(harness)[0];
    ASSERT_EQ(row->children().size(), 2u);
    EXPECT_FLOAT_EQ(row->bounds().width, 100.0f);
    EXPECT_FLOAT_EQ(row->children()[0]->bounds().x, 0.0f);
    EXPECT_FLOAT_EQ(row->children()[1]->bounds().x, 15.0f);
}

TEST(FlexLayout, IndividualGrowPropagatesToParent)
{
    FlexStyle growStyle;
    growStyle.grow = 2.0f;
    WidgetPtr first = SizedBox(0, 10);
    first->setFlexStyle(growStyle);

    Harness harness(Row({std::move(first), Spacer(1.0f)}).build());

    harness.frame(Size{300.0f, 50.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().width, 200.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().width, 100.0f);
}

TEST(FlexLayout, RowWrapPlacesChildrenOnTwoLines)
{
    Harness harness(
        Row({SizedBox(40, 10), SizedBox(40, 10), SizedBox(40, 10)}).wrap(FlexWrap::Wrap).spacing(10.0f));

    harness.frame(Size{100.0f, 200.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().y, 0.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().y, 0.0f);
    EXPECT_FLOAT_EQ(kids[2]->bounds().x, 0.0f);
    EXPECT_FLOAT_EQ(kids[2]->bounds().y, 20.0f);
}

TEST(FlexLayout, BuilderMarginReservesSpace)
{
    Harness harness(Row({SizedBox(40, 20).margin(EdgeInsets::only(0.0f, 0.0f, 0.0f, 10.0f)),
                         SizedBox(40, 20)}));

    harness.frame(Size{300.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().x, 10.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 50.0f);
}

TEST(FlexLayout, RowShrinksOverflowingChildren)
{
    Harness harness(Row({SizedBox(80, 10), SizedBox(80, 10)}));

    harness.frame(Size{100.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().width, 50.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().width, 50.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().x, 50.0f);
}

TEST(FlexLayout, FlexShrinkFactorIsRespectedThroughTheBuilder)
{
    Harness harness(Row({SizedBox(80, 10).flexShrink(0.0f), SizedBox(80, 10)}));

    harness.frame(Size{100.0f, 100.0f});

    const auto& kids = children(harness);
    EXPECT_FLOAT_EQ(kids[0]->bounds().width, 80.0f);
    EXPECT_FLOAT_EQ(kids[1]->bounds().width, 20.0f);
}

TEST(FlexLayout, WrappedRowInsideBoundedColumnDoesNotOverlapSiblings)
{
    // Regression: the wrapping row must be measured against the column's real
    // width, otherwise it reports a single line and overlaps what follows it.
    Harness harness(Column({
                        Row({SizedBox(400, 20), SizedBox(400, 20), SizedBox(400, 20)})
                            .wrap(FlexWrap::Wrap)
                            .spacing(6.0f),
                        SizedBox(200, 10),
                    })
                        .spacing(8.0f));

    harness.frame(Size{920.0f, 600.0f});

    const auto& kids = children(harness);
    ASSERT_EQ(kids.size(), 2u);
    Widget* wrapRow = kids[0];
    ASSERT_EQ(wrapRow->children().size(), 3u);

    // 400 + 6 + 400 fits into 920, the third item wraps: 20 + 6 + 20 = 46.
    EXPECT_NEAR(wrapRow->bounds().height, 46.0f, 0.01f);
    EXPECT_NEAR(wrapRow->children()[2]->bounds().y, wrapRow->bounds().y + 26.0f, 0.01f);
    // the sibling starts below the wrapped row plus the container gap
    EXPECT_NEAR(kids[1]->bounds().y, wrapRow->bounds().bottom() + 8.0f, 0.01f);
    EXPECT_GE(kids[1]->bounds().y, wrapRow->bounds().bottom());
}
