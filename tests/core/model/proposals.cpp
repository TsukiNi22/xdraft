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
##  @file proposals.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/proposals.hpp"
#include "support/Project.hpp"

using xdraft::test::add;

TEST(Proposals, WaitUntilTheyAreAccepted)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    const std::string id = xdraft::model::add_proposal(workspace, add("A", "class"), "add A", "mcp");

    EXPECT_TRUE(workspace.project().design.empty());
    ASSERT_EQ(xdraft::model::list_proposals(project.folder).size(), 1U);
    EXPECT_EQ(xdraft::model::load_proposal(project.folder, id).summary, "add A");
    (void)xdraft::model::accept_proposal(workspace, id, "cli");
    EXPECT_TRUE(workspace.project().design.contains("A"));
    EXPECT_TRUE(xdraft::model::list_proposals(project.folder).empty());
}

TEST(Proposals, AreRemovedWhenRejected)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    const std::string id = xdraft::model::add_proposal(workspace, add("A", "class"), "add A", "mcp");

    xdraft::model::reject_proposal(project.folder, id);
    EXPECT_TRUE(xdraft::model::list_proposals(project.folder).empty());
    EXPECT_CODE(xdraft::model::load_proposal(project.folder, id), UnknownId);
}

TEST(Proposals, StayWhenTheyNoLongerApply)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    const std::string id = xdraft::model::add_proposal(workspace, add("A", "class"), "add A", "mcp");

    (void)workspace.edit(add("A", "class"), "test");
    EXPECT_CODE(xdraft::model::accept_proposal(workspace, id, "cli"), InvalidAction);
    EXPECT_EQ(xdraft::model::list_proposals(project.folder).size(), 1U);
}

TEST(Proposals, RefuseWhatDoesNothingOrDoesNotApply)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    EXPECT_CODE(xdraft::model::add_proposal(workspace, xdraft::model::Value::array(), "nothing", "mcp"), InvalidArgument);
    EXPECT_CODE(xdraft::model::add_proposal(workspace, {{"op", "remove"}, {"id", "A"}}, "remove", "mcp"), InvalidAction);
}

TEST(Proposals, NeverLeaveTheirFolder)
{
    const xdraft::test::Project project;

    EXPECT_CODE(xdraft::model::load_proposal(project.folder, "../project"), UnknownId);
    EXPECT_CODE((xdraft::model::reject_proposal(project.folder, "../project"), 0), UnknownId);
}
