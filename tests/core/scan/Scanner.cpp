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
##  @file Scanner.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/scan/Scanner.hpp"
#include "support/Project.hpp"

// A project linked to a folder of code beside it
static xdraft::model::Workspace linked(const xdraft::test::Project& project)
{
    xdraft::model::Workspace workspace = project.workspace();

    (void)xdraft::scan::link_project(workspace, project.sandbox.path("code"));
    return workspace;
}

static void source(const xdraft::test::Project& project, const std::string& relative, const std::string& content)
{
    const std::filesystem::path path = project.sandbox.path("code") / relative;

    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << content;
}

TEST(Scanner, LinkEnablesThePacksOfTheLanguages)
{
    const xdraft::test::Project project;
    source(project, "app/models.py", "class Item:\n    pass\n");
    xdraft::model::Workspace workspace = project.workspace();

    const xdraft::scan::Linked link = xdraft::scan::link_project(workspace, project.sandbox.path("code"));
    EXPECT_EQ(link.languages, std::vector<std::string>{"python"});
    EXPECT_EQ(link.packs, std::vector<std::string>{"python"});
    EXPECT_EQ(workspace.project().config.linkPath, "../code"); // relative: both may move together
    xdraft::scan::forget_link(workspace);
    EXPECT_TRUE(workspace.project().config.linkPath.empty());
}

TEST(Scanner, FillsTheMapAndLeavesTheDesign)
{
    const xdraft::test::Project project;
    source(project, "app/models.py",
        "class Item:\n    def price(self) -> int:\n        return 1\n\n\ndef total() -> int:\n    return 0\n");
    xdraft::model::Workspace workspace = linked(project);

    const xdraft::scan::Report report = xdraft::scan::scan_project(workspace, "test");
    EXPECT_EQ(report.files, 1U);
    EXPECT_TRUE(report.version.empty()); // there was no map to keep
    EXPECT_TRUE(workspace.project().map.contains("app/Item"));
    EXPECT_TRUE(workspace.project().map.contains("app/total"));
    EXPECT_TRUE(workspace.project().design.empty());
    EXPECT_NE(xdraft::scan::report_text(report).find("1 file(s)"), std::string::npos);
}

TEST(Scanner, KeepsTheFormerMapAsAVersion)
{
    const xdraft::test::Project project;
    source(project, "app/models.py", "class Item:\n    pass\n");
    xdraft::model::Workspace workspace = linked(project);

    (void)xdraft::scan::scan_project(workspace, "test");
    source(project, "app/models.py", "class Cart:\n    pass\n");
    const xdraft::scan::Report report = xdraft::scan::scan_project(workspace, "test");
    EXPECT_FALSE(report.version.empty());
    EXPECT_TRUE(workspace.project().map.contains("app/Cart"));
    EXPECT_FALSE(workspace.project().map.contains("app/Item"));
}

TEST(Scanner, ReportsACycleOfIncludes)
{
    const xdraft::test::Project project;
    source(project, "app/a.h", "#include \"b.h\"\nstruct A { int x; };\n");
    source(project, "app/b.h", "#include \"a.h\"\nstruct B { int y; };\n");
    xdraft::model::Workspace workspace = linked(project);

    EXPECT_EQ(xdraft::scan::scan_project(workspace, "test").cycles.size(), 1U);
}

TEST(Scanner, LeavesOutWhatToolsMade)
{
    const xdraft::test::Project project;
    source(project, "app/models.py", "class Item:\n    pass\n");
    source(project, "node_modules/lib/index.js", "class Other {}\n");
    source(project, "out/CMakeCache.txt", "");
    source(project, "out/generated.py", "class Made:\n    pass\n");
    xdraft::model::Workspace workspace = linked(project);

    EXPECT_EQ(xdraft::scan::scan_project(workspace, "test").files, 1U);
}

TEST(Scanner, RefusesWhatItCannotRead)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    EXPECT_CODE(xdraft::scan::scan_project(workspace, "test"), InvalidAction);
    EXPECT_CODE(xdraft::scan::link_project(workspace, project.sandbox.path("none")), Read);
}
