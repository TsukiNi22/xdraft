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
##  @file declaration.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/declaration.hpp"
#include "support/Project.hpp"

TEST(Declaration, ReadsAMethod)
{
    const xdraft::model::Member member = xdraft::model::parse_member("- load(path: Path, n: map<a, b>): bool static abstract exit: x - summary");

    EXPECT_EQ(member.name, "load");
    EXPECT_EQ(member.kind, "method");
    EXPECT_EQ(member.visibility, "private");
    EXPECT_EQ(member.type, "bool");
    ASSERT_EQ(member.params.size(), 2U);
    EXPECT_EQ(member.params[0].name, "path");
    EXPECT_EQ(member.params[1].type, "map<a, b>");
    EXPECT_TRUE(member.isStatic);
    EXPECT_TRUE(member.isAbstract);
    EXPECT_EQ(member.exit, "x");
    EXPECT_EQ(member.summary, "summary");
}

TEST(Declaration, ReadsAFieldAndTheVisibilityMarks)
{
    const xdraft::model::Member field = xdraft::model::parse_member("# count: int");

    EXPECT_EQ(field.kind, "field");
    EXPECT_EQ(field.visibility, "protected");
    EXPECT_EQ(field.type, "int");
    EXPECT_EQ(xdraft::model::parse_member("~ a").visibility, "internal");
    EXPECT_EQ(xdraft::model::parse_member("+ a").visibility, "public");
    EXPECT_EQ(xdraft::model::parse_member("a").visibility, "public");
}

TEST(Declaration, KeepsTheNamespaceOfAType)
{
    EXPECT_EQ(xdraft::model::parse_member("path: std::filesystem::path").type, "std::filesystem::path");
}

TEST(Declaration, RefusesWhatCanNotBeRead)
{
    EXPECT_CODE(xdraft::model::parse_member("load(path: Path"), Parser);
    EXPECT_CODE(xdraft::model::parse_member("load() oops"), Parser);
    EXPECT_CODE(xdraft::model::parse_member(""), Parser);
}

TEST(Declaration, RemovesByNameOrByParameters)
{
    const xdraft::model::Value byName = xdraft::model::member_removal("a", "load");
    const xdraft::model::Value bySignature = xdraft::model::member_removal("a", "load(path: Path)");

    EXPECT_EQ(byName.value("op", ""), "member_remove");
    EXPECT_FALSE(byName.contains("params"));
    ASSERT_TRUE(bySignature.contains("params"));
    EXPECT_EQ(bySignature.at("params").size(), 1U);
}
