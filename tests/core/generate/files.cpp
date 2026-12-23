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
##  @file files.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/files.hpp"
#include "support/Project.hpp"

TEST(Files, KnowsAPathThatStaysInItsFolder)
{
    EXPECT_TRUE(xdraft::generate::inside_path("a/b.hpp"));
    for (const std::string& path: {"", "/a", "a/", "../a", "a/./b", "a//b", "a\\b", "c:a"})
        EXPECT_FALSE(xdraft::generate::inside_path(path)) << path;
}

TEST(Files, WritesOnlyWhatIsNotThere)
{
    const xdraft::test::Project project;
    const std::filesystem::path out = project.sandbox.path("out");
    const std::vector<xdraft::generate::GeneratedFile> files = {{.path = "a/b.txt", .content = "text"}};

    EXPECT_EQ(xdraft::generate::write_new(files, out).written.size(), 1U);
    EXPECT_EQ(xdraft::generate::write_new(files, out).kept.size(), 1U);
    EXPECT_EQ(xdraft::generate::write_new({{.path = "a/b.txt/c", .content = ""}}, out).refused.size(), 1U);
    EXPECT_CODE(xdraft::generate::write_new({{.path = "../out.txt", .content = ""}}, out), InvalidArgument);
}

TEST(Files, NeverWritesInTheLinkedProject)
{
    const xdraft::test::Project project;
    xdraft::model::Project model = project.workspace().project();

    model.config.linkPath = "../code";
    EXPECT_CODE(xdraft::generate::check_output_folder(model, project.sandbox.path("code")), InvalidAction);
    EXPECT_CODE(xdraft::generate::check_output_folder(model, project.sandbox.path("code/gen")), InvalidAction);
    EXPECT_NO_THROW(xdraft::generate::check_output_folder(model, project.sandbox.path("out")));
}
