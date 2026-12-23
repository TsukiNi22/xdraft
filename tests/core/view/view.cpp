/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file view.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/view/view.hpp"
#include "support/Project.hpp"
#include <algorithm>

using xdraft::test::add;
using xdraft::test::link;

static xdraft::view::View view_of(xdraft::model::Workspace& workspace, const std::vector<xdraft::check::Finding>& findings = {})
{
    const xdraft::pack::PackSet packs(workspace.project().config.packs, {});

    return xdraft::view::build_view(workspace.project().design, {}, packs, findings);
}

// Throws, so the test fails, when there is no such box
static const xdraft::view::Box& box_of(const xdraft::view::View& view, const std::string& id)
{
    const auto it = std::ranges::find(view.boxes, id, &xdraft::view::Box::id);

    return view.boxes.at(static_cast<std::size_t>(std::distance(view.boxes.begin(), it)));
}

TEST(View, IsEmptyWithoutElements)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    const xdraft::view::View view = view_of(workspace);

    EXPECT_TRUE(view.boxes.empty());
    EXPECT_TRUE(view.frames.empty());
    EXPECT_EQ(view.bounds.width, 0);
}

TEST(View, DrawsAModuleAroundWhatItHolds)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit({add("shop", "module"), add("shop/Cart", "class")}, "test");
    const xdraft::view::View view = view_of(workspace);

    ASSERT_EQ(view.frames.size(), 1U);
    ASSERT_EQ(view.boxes.size(), 1U);
    const xdraft::view::Rect& frame = view.frames.front().area;
    const xdraft::view::Rect& box = view.boxes.front().area;
    EXPECT_EQ(view.boxes.front().title, "Cart");
    EXPECT_LT(frame.x, box.x);
    EXPECT_LT(frame.y, box.y);
    EXPECT_GT(frame.x + frame.width, box.x + box.width);
    EXPECT_GT(frame.y + frame.height, box.y + box.height);
}

TEST(View, ListsTheOuterFramesFirst)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit({add("shop", "module"), add("shop/sales", "module")}, "test");
    const xdraft::view::View view = view_of(workspace);

    ASSERT_EQ(view.frames.size(), 2U);
    EXPECT_EQ(view.frames.front().id, "shop");
    EXPECT_EQ(view.frames.back().depth, 1U);
}

TEST(View, MarksTheEdgesOfACycle)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit({add("A", "class"), add("B", "class"), add("C", "class"), link("A", "uses", "B"),
        link("B", "uses", "A"), link("A", "uses", "C")}, "test");
    const xdraft::view::View view = view_of(workspace);

    ASSERT_EQ(view.edges.size(), 3U);
    for (const xdraft::view::Edge& edge: view.edges)
        EXPECT_EQ(edge.inCycle, edge.to != "C") << edge.from << " -> " << edge.to;
}

TEST(View, ShowsTheWorstSeverity)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit(add("A", "class"), "test");
    const xdraft::view::View view = view_of(workspace, {
        {.severity = "info", .code = "x", .element = "A", .message = "", .others = {}},
        {.severity = "error", .code = "y", .element = "A", .message = "", .others = {}},
        {.severity = "warning", .code = "z", .element = "A", .message = "", .others = {}},
    });

    EXPECT_EQ(box_of(view, "A").severity, "error");
}

TEST(View, MovesAModuleWithItsContent)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit({add("shop", "module"), add("shop/Cart", "class"), add("Other", "class")}, "test");
    const xdraft::view::View view = view_of(workspace);
    const xdraft::model::Positions positions = xdraft::view::moved(view, "shop", 10, 20);
    const xdraft::view::Rect& cart = box_of(view, "shop/Cart").area;

    ASSERT_TRUE(positions.contains("shop/Cart"));
    EXPECT_FALSE(positions.contains("Other"));
    EXPECT_EQ(positions.at("shop/Cart").x, cart.x + 10);
    EXPECT_EQ(positions.at("shop/Cart").y, cart.y + 20);
    EXPECT_TRUE(xdraft::view::moved(view, "Unknown", 1, 1).empty());
}

TEST(View, FindsTheBorderTowardAPoint)
{
    const xdraft::view::Rect area{0, 0, 100, 50};
    const xdraft::view::Point right = xdraft::view::border_of(area, {500, 25});
    const xdraft::view::Point center = xdraft::view::border_of(area, {50, 25});

    EXPECT_EQ(right.x, 100);
    EXPECT_EQ(right.y, 25);
    EXPECT_EQ(center.x, 50);
}
