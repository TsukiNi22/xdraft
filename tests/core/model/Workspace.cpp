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
##  @file Workspace.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "support/Project.hpp"

using xdraft::test::add;

TEST(Workspace, UndoesAndRedoesAnEdit)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    EXPECT_FALSE(workspace.undo("test"));
    (void)workspace.edit(add("A", "class"), "test");
    EXPECT_TRUE(workspace.canUndo());
    EXPECT_TRUE(workspace.undo("test"));
    EXPECT_TRUE(workspace.project().design.empty());
    EXPECT_FALSE(std::filesystem::exists(project.folder / "design" / "A.toml"));
    EXPECT_TRUE(workspace.redo("test"));
    EXPECT_TRUE(workspace.project().design.contains("A"));
    EXPECT_FALSE(workspace.redo("test"));
}

TEST(Workspace, WritesNothingOfAPreview)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    EXPECT_EQ(workspace.preview(add("A", "class")).size(), 1U);
    EXPECT_TRUE(workspace.project().design.empty());
    EXPECT_FALSE(std::filesystem::exists(project.folder / "design" / "A.toml"));
}

TEST(Workspace, KeepsTheEditsOfAnotherWriter)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace first = project.workspace();
    xdraft::model::Workspace second = project.workspace();

    (void)first.edit(add("A", "class"), "test");
    (void)second.edit(add("B", "class"), "test");
    EXPECT_TRUE(second.project().design.contains("A"));
    EXPECT_TRUE(first.refresh());
    EXPECT_TRUE(first.project().design.contains("B"));
    EXPECT_FALSE(first.refresh());
}

TEST(Workspace, KeepsAHistory)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit(add("A", "class"), "one");
    (void)workspace.edit(add("B", "class"), "two");
    EXPECT_EQ(workspace.history(10).size(), 2U);
    EXPECT_EQ(workspace.history(1).size(), 1U);
}

TEST(Workspace, KeepsPositionsAndSettings)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    workspace.setPositions("design", {{"A", {.x = 10, .y = 20}}});
    workspace.setSetting("mcp.level", "read");
    EXPECT_EQ(workspace.project().config.level, xdraft::model::McpLevel::Read);
    EXPECT_EQ(project.workspace().project().layout.at("design").at("A").y, 20);
    EXPECT_CODE((workspace.setPositions("other", {}), 0), InvalidArgument);
}

TEST(Workspace, TakesBackAMoveAndARename)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit(add("A", "class"), "test", {{"A", {.x = 1, .y = 2}}});
    EXPECT_FALSE(workspace.movesOnly(false));
    workspace.setPositions("design", {{"A", {.x = 10, .y = 20}}});
    EXPECT_TRUE(workspace.movesOnly(false));
    EXPECT_TRUE(workspace.undo("test"));
    EXPECT_EQ(project.workspace().project().layout.at("design").at("A").x, 1);
    EXPECT_TRUE(workspace.redo("test"));
    EXPECT_EQ(project.workspace().project().layout.at("design").at("A").x, 10);

    (void)workspace.edit({{"op", "rename"}, {"id", "A"}, {"to", "B"}}, "test");
    EXPECT_EQ(project.workspace().project().layout.at("design").at("B").x, 10);
    EXPECT_FALSE(project.workspace().project().layout.at("design").contains("A"));
    EXPECT_TRUE(workspace.undo("test"));
    EXPECT_EQ(project.workspace().project().layout.at("design").at("A").x, 10);
}
