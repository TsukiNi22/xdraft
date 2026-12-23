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
##  @file store.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "support/Project.hpp"

TEST(Store, CreatesAndLoadsAProject)
{
    const xdraft::test::Project project;
    const xdraft::model::Project loaded = xdraft::model::load_project(project.folder);

    EXPECT_EQ(loaded.config.name, "shop");
    ASSERT_EQ(loaded.config.packs.size(), 1U);
    EXPECT_EQ(loaded.config.packs.front(), "object");
    EXPECT_EQ(loaded.config.level, xdraft::model::McpLevel::Propose);
    EXPECT_TRUE(loaded.design.empty());
}

TEST(Store, NeverReplacesAProject)
{
    const xdraft::test::Project project;

    EXPECT_CODE((xdraft::model::create_project(project.folder, "shop", {"object"}), 0), InvalidAction);
}

TEST(Store, FindsTheProjectFromInsideAndAbove)
{
    const xdraft::test::Project project;
    const std::filesystem::path below = project.sandbox.path("sources/deep");

    std::filesystem::create_directories(below);
    EXPECT_EQ(xdraft::model::find_project(project.folder), project.folder);
    EXPECT_EQ(xdraft::model::find_project(below), project.folder);
    xdraft::model::create_project(project.sandbox.path("other.xdraft"), "other", {});
    EXPECT_CODE(xdraft::model::find_project(below), InvalidArgument);
}

TEST(Store, TellsWhenThereIsNoProject)
{
    const x::testkit::Sandbox sandbox;

    EXPECT_CODE(xdraft::model::load_project(sandbox.path("none.xdraft")), Read);
    EXPECT_CODE(xdraft::model::find_project(sandbox.path()), Read);
}

TEST(Store, RefusesAnotherFormat)
{
    const xdraft::test::Project project;

    project.write("project.toml", "format = 2\nname = \"shop\"\n");
    EXPECT_CODE(xdraft::model::load_project(project.folder), Parser);
}

TEST(Store, RefusesAFileThatIsNotAnElementName)
{
    const xdraft::test::Project project;

    project.write("design/1st.toml", "kind = \"class\"\n");
    EXPECT_CODE(xdraft::model::load_project(project.folder), Parser);
}

TEST(Store, ReadsBackWhatWasEdited)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    const std::string before = xdraft::model::signature(project.folder);

    (void)workspace.edit(xdraft::test::add("core/Store", "class"), "test");
    const xdraft::model::Project loaded = xdraft::model::load_project(project.folder);

    EXPECT_TRUE(std::filesystem::is_regular_file(project.folder / "design" / "core" / "_module.toml"));
    EXPECT_TRUE(std::filesystem::is_regular_file(project.folder / "design" / "core" / "Store.toml"));
    EXPECT_EQ(loaded.design, workspace.project().design);
    EXPECT_NE(xdraft::model::signature(project.folder), before);
}
