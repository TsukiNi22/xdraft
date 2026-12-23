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
##  @file skeleton.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/skeleton.hpp"
#include "support/Project.hpp"
#include <algorithm>

using xdraft::test::add;

static xdraft::generate::Skeleton skeleton_of(const xdraft::test::Project& project,
    const xdraft::generate::SkeletonOptions& options = {})
{
    xdraft::model::Workspace workspace = project.workspace();
    const xdraft::pack::PackSet packs(workspace.project().config.packs, xdraft::pack::project_folders(project.folder));

    return xdraft::generate::make_skeleton(workspace.project(), packs, options);
}

static void add_class(const xdraft::test::Project& project)
{
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit({add("io/Reader", "class")}, "test");
}

static bool made(const xdraft::generate::Skeleton& skeleton, std::string_view path)
{
    return std::ranges::any_of(skeleton.files,
        [path](const xdraft::generate::GeneratedFile& file) {return file.path == path;});
}

TEST(Skeleton, MakesTheFilesOfThePack)
{
    const xdraft::test::Project project({"cpp"});

    add_class(project);
    const xdraft::generate::Skeleton skeleton = skeleton_of(project);

    EXPECT_TRUE(made(skeleton, "include/io/Reader.hpp"));
    EXPECT_TRUE(made(skeleton, "src/io/Reader.cpp"));
    EXPECT_NE(skeleton.files.front().content.find("Reader"), std::string::npos);
}

TEST(Skeleton, SaysWhatHasNoTemplate)
{
    const xdraft::test::Project project;

    add_class(project);
    const xdraft::generate::Skeleton skeleton = skeleton_of(project);

    EXPECT_TRUE(skeleton.files.empty());
    ASSERT_EQ(skeleton.notes.size(), 1U);
    EXPECT_NE(skeleton.notes[0].find("no template"), std::string::npos);
}

TEST(Skeleton, RefusesAnUnknownModule)
{
    const xdraft::test::Project project({"cpp"});

    add_class(project);
    EXPECT_CODE(skeleton_of(project, {.module = "net", .pack = ""}), UnknownId);
    EXPECT_FALSE(skeleton_of(project, {.module = "io", .pack = ""}).files.empty());
}
