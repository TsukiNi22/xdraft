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
##  @file Screen.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/proposals.hpp"
#include "xdraft/ui/tty/Screen.hpp"
#include "xdraft/ui/actions.hpp"
#include "support/Project.hpp"

static void press(xdraft::tty::Screen& screen, std::string_view name)
{
    screen.handle(x::term::parse_key(name).value());
}

// The first key of an action shared with the other editors
static void action(xdraft::tty::Screen& screen, std::string_view id)
{
    press(screen, xdraft::ui::keys_of(id, xdraft::ui::Front::Tty).front());
}

static void enter(xdraft::tty::Screen& screen, std::string_view text)
{
    for (const char c: text)
        screen.handle(x::term::Key{.code = x::term::KeyCode::Char, .ch = static_cast<char32_t>(c)});
    press(screen, "enter");
}

static std::string drawn(xdraft::tty::Screen& screen)
{
    x::term::Grid grid(x::term::Size{100, 30});

    (void)screen.draw(grid);
    return grid.plain();
}

TEST(Screen, AddUndoAndRemove)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    xdraft::tty::Screen screen(workspace, project.sandbox.path("trust.toml"), {});

    action(screen, "new");
    enter(screen, "Store class");
    ASSERT_TRUE(workspace.project().design.contains("Store"));
    EXPECT_NE(drawn(screen).find("Store"), std::string::npos);
    press(screen, "u");
    EXPECT_FALSE(workspace.project().design.contains("Store"));
    action(screen, "new");
    enter(screen, "Store class");
    press(screen, "d");
    press(screen, "n");
    EXPECT_TRUE(workspace.project().design.contains("Store"));
    press(screen, "d");
    press(screen, "y");
    EXPECT_FALSE(workspace.project().design.contains("Store"));
}

TEST(Screen, ShowWhatAnEditRefuses)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    xdraft::tty::Screen screen(workspace, project.sandbox.path("trust.toml"), {});

    action(screen, "new");
    enter(screen, "alone");
    EXPECT_NE(screen.message().find("<id> <kind>"), std::string::npos);
    EXPECT_TRUE(workspace.project().design.empty());
    enter(screen, " class"); // what was typed stays in the field, only the end is added
    EXPECT_TRUE(workspace.project().design.contains("alone"));
}

TEST(Screen, KeepASummaryOfSeveralLines)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    (void)workspace.edit(xdraft::test::add("A", "class"), "test");
    (void)workspace.edit({{"op", "set"}, {"id", "A"}, {"summary", "one\ntwo"}}, "test");
    xdraft::tty::Screen screen(workspace, project.sandbox.path("trust.toml"), {});

    action(screen, "summary");
    enter(screen, "x");
    EXPECT_EQ(workspace.project().design.at("A").summary, "one\ntwo");
}

TEST(Screen, ChangeTheTabsAndQuit)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    xdraft::tty::Screen screen(workspace, project.sandbox.path("trust.toml"), {});

    press(screen, "tab");
    EXPECT_EQ(screen.tab(), xdraft::tty::Tab::Checks);
    press(screen, "3");
    EXPECT_EQ(screen.tab(), xdraft::tty::Tab::Proposals);
    press(screen, "escape");
    EXPECT_EQ(screen.tab(), xdraft::tty::Tab::Tree);
    EXPECT_FALSE(screen.done());
    action(screen, "quit");
    EXPECT_TRUE(screen.done());
}

TEST(Screen, AcceptAProposal)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)xdraft::model::add_proposal(workspace, xdraft::test::add("A", "class"), "add A", "test");
    xdraft::tty::Screen screen(workspace, project.sandbox.path("trust.toml"), {});
    press(screen, "3");
    action(screen, "accept");
    EXPECT_TRUE(workspace.project().design.contains("A"));
    EXPECT_TRUE(xdraft::model::list_proposals(project.folder).empty());
}

TEST(Screen, AcceptAGap)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    xdraft::model::Element element;
    element.id = "B";
    element.kind = "class";
    (void)workspace.replaceMap({{"B", element}}, "test");
    xdraft::tty::Screen screen(workspace, project.sandbox.path("trust.toml"), {});

    press(screen, "4");
    EXPECT_EQ(screen.tab(), xdraft::tty::Tab::Gaps);
    EXPECT_NE(drawn(screen).find("not_in_design"), std::string::npos);
    action(screen, "accept");
    EXPECT_TRUE(workspace.project().design.contains("B"));
}
