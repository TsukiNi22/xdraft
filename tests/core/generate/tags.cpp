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
##  @file tags.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/model/declaration.hpp"
#include "xdraft/core/generate/tags.hpp"
#include "xdraft/core/model/codec.hpp"
#include "support/Project.hpp"

using xdraft::test::link;
using xdraft::test::add;

TEST(Tags, WritesNamesInSnakeCase)
{
    EXPECT_EQ(xdraft::generate::snake_case("HttpServer"), "http_server");
    EXPECT_EQ(xdraft::generate::snake_case("HTTPServer"), "http_server");
    EXPECT_EQ(xdraft::generate::snake_case("a b-c_"), "a_b_c");
}

TEST(Tags, GiveTheMembersAndTheParents)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();
    const xdraft::model::Value member = xdraft::model::to_value(xdraft::model::parse_member("- open(path: string): bool"));

    (void)workspace.edit({add("io/File", "class"), add("io/Reader", "class"), link("io/Reader", "inherits", "io/File"),
        {{"op", "member_put"}, {"id", "io/Reader"}, {"member", member}}}, "test");

    const xdraft::pack::PackSet packs(workspace.project().config.packs, xdraft::pack::project_folders(project.folder));
    const xdraft::model::Elements& elements = workspace.project().design;
    const xdraft::model::Value tags = xdraft::generate::tags_of(elements, elements.at("io/Reader"), packs, "shop");

    EXPECT_EQ(tags.value("name", ""), "Reader");
    EXPECT_EQ(tags.value("scope", ""), "io");
    EXPECT_EQ(tags.value("project", ""), "shop");
    ASSERT_EQ(tags.at("methods").size(), 1U);
    EXPECT_EQ(tags.at("private_methods").size(), 1U);
    EXPECT_TRUE(tags.at("public_methods").empty());
    ASSERT_EQ(tags.at("bases").size(), 1U);
    EXPECT_EQ(tags.at("bases")[0].value("relative", ""), "./File");
}

TEST(Tags, PutASummaryOfSeveralLinesOnOne)
{
    EXPECT_EQ(xdraft::generate::one_line("the file\r\nof the shop\nread once"), "the file of the shop read once");
}
