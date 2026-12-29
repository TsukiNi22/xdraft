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
##  @file Board.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/proposals.hpp"
#include "xdraft/ui/shared/Board.hpp"
#include "support/Project.hpp"

using xdraft::test::add;

static xdraft::ui::Board board_of(const xdraft::test::Project& project)
{
    return xdraft::ui::Board(project.folder, project.sandbox.path("trust.json"), "test", project.runtime);
}

TEST(Board, ShowsWhatItEdits)
{
    const xdraft::test::Project project;
    xdraft::ui::Board board = board_of(project);

    EXPECT_EQ(board.edit(add("A", "class")).size(), 1U);
    EXPECT_TRUE(board.elements().contains("A"));
    EXPECT_EQ(board.view().boxes.size(), 1U);
    EXPECT_TRUE(board.undo());
    EXPECT_TRUE(board.elements().empty());
    EXPECT_TRUE(board.redo());
    EXPECT_TRUE(board.elements().contains("A"));
}

TEST(Board, KeepsThePositionOfAMove)
{
    const xdraft::test::Project project;
    xdraft::ui::Board board = board_of(project);

    (void)board.edit(add("A", "class"));
    const xdraft::view::Rect before = board.view().boxes.front().area;
    board.move("A", 30, 40);

    EXPECT_EQ(board_of(project).view().boxes.front().area.x, before.x + 30);
    EXPECT_EQ(board_of(project).view().boxes.front().area.y, before.y + 40);
}

TEST(Board, MovesManyInOneStep)
{
    const xdraft::test::Project project;
    xdraft::ui::Board board = board_of(project);

    (void)board.edit(add("A", "class"));
    (void)board.edit(add("B", "class"));
    const std::vector<xdraft::view::Box> before = board.view().boxes;
    board.moveAll(std::vector<std::string>{"A", "B"}, 30, 40);
    EXPECT_EQ(board.view().boxes.back().area.x, before.back().area.x + 30);
    EXPECT_TRUE(board.undo());
    EXPECT_EQ(board.view().boxes.front().area.x, before.front().area.x);
    EXPECT_EQ(board.view().boxes.back().area.x, before.back().area.x);
}

TEST(Board, NeverEditsTheMap)
{
    const xdraft::test::Project project;
    xdraft::ui::Board board = board_of(project);

    board.setMap(true);
    EXPECT_CODE(board.edit(add("A", "class")), InvalidAction);
    EXPECT_CODE(board.undo(), InvalidAction);
}

TEST(Board, SeesTheEditsAndProposalsOfOthers)
{
    const xdraft::test::Project project;
    xdraft::ui::Board board = board_of(project);
    xdraft::model::Workspace other = project.workspace();

    EXPECT_FALSE(board.refresh());
    (void)other.edit(add("A", "class"), "mcp");
    EXPECT_TRUE(board.refresh());
    EXPECT_TRUE(board.elements().contains("A"));

    const std::string id = xdraft::model::add_proposal(other, add("B", "class"), "add B", "mcp");
    EXPECT_TRUE(board.refresh());
    ASSERT_EQ(board.proposals().size(), 1U);
    (void)board.accept(id);
    EXPECT_TRUE(board.elements().contains("B"));
    EXPECT_TRUE(board.proposals().empty());
}

TEST(Board, AcceptsAGapFromTheMapView)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace other = project.workspace();
    xdraft::model::Element element;
    element.id = "B";
    element.kind = "class";
    (void)other.replaceMap({{"B", element}}, "test");
    xdraft::ui::Board board = board_of(project);

    ASSERT_EQ(board.gaps().size(), 1U);
    board.setMap(true);
    EXPECT_EQ(board.acceptGaps({"not_in_design:B"}).size(), 1U);
    EXPECT_TRUE(board.gaps().empty());
}
