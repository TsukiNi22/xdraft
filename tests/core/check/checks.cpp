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
##  @file checks.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/declaration.hpp"
#include "xdraft/core/check/checks.hpp"
#include "xdraft/core/model/codec.hpp"
#include "support/Project.hpp"
#include <algorithm>

using xdraft::test::link;
using xdraft::test::add;

static xdraft::model::Value member_put(const std::string& id, const std::string& declaration)
{
    return {{"op", "member_put"}, {"id", id}, {"member", xdraft::model::to_value(xdraft::model::parse_member(declaration))}};
}

// The findings of a design built from these operations
static std::vector<xdraft::check::Finding> findings_of(const xdraft::test::Project& project, const xdraft::model::Value& ops)
{
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit(ops, "test");
    const xdraft::pack::PackSet packs(workspace.project().config.packs, xdraft::pack::project_folders(project.folder));
    return xdraft::check::run_checks(workspace.project(), packs);
}

static bool has(const std::vector<xdraft::check::Finding>& findings, std::string_view code)
{
    return std::ranges::any_of(findings, [code](const xdraft::check::Finding& finding) {return finding.code == code;});
}

TEST(Checks, FindNothingInACleanDesign)
{
    const xdraft::test::Project project;
    const std::vector<xdraft::check::Finding> findings = findings_of(project,
        {add("A", "class"), add("B", "class"), link("A", "depends", "B")});

    EXPECT_TRUE(findings.empty()) << xdraft::check::findings_text(findings);
}

TEST(Checks, FindInheritanceCycles)
{
    const xdraft::test::Project project;

    EXPECT_TRUE(has(findings_of(project, {add("A", "class"), add("B", "class"),
        link("A", "inherits", "B"), link("B", "inherits", "A")}), "inheritance-cycle"));
}

TEST(Checks, FindModuleCycles)
{
    const xdraft::test::Project project;

    EXPECT_TRUE(has(findings_of(project, {add("a/A", "class"), add("b/B", "class"), add("b/C", "class"),
        link("a/A", "depends", "b/B"), link("b/C", "depends", "a/A")}), "module-cycle"));
}

TEST(Checks, FindTheMissingMethodsOfAnInterface)
{
    const xdraft::test::Project project;
    const xdraft::model::Value ops = {add("I", "interface"), add("A", "class"), member_put("I", "run(): void"),
        link("A", "implements", "I")};

    EXPECT_TRUE(has(findings_of(project, ops), "missing-method"));
    EXPECT_FALSE(has(findings_of(project, member_put("A", "run(): void")), "missing-method"));
}

TEST(Checks, FindUnknownKindsTypesAndLinks)
{
    const xdraft::test::Project project;
    const std::vector<xdraft::check::Finding> findings = findings_of(project,
        {add("A", "gizmo"), add("B", "class"), member_put("B", "size: Missing"), link("B", "teleports", "A")});

    EXPECT_TRUE(has(findings, "unknown-kind"));
    EXPECT_TRUE(has(findings, "unknown-type"));
    EXPECT_TRUE(has(findings, "unknown-link"));
}

TEST(Checks, FollowTheLayersAndRulesOfTheProject)
{
    const xdraft::test::Project project;

    project.write("project.toml", "format = 1\nname = \"shop\"\npacks = [\"object\"]\n"
        "[[layers]]\nname = \"core\"\nmodules = [\"core/**\"]\ndenied = [\"ui\"]\n"
        "[[layers]]\nname = \"ui\"\nmodules = [\"ui/**\"]\n"
        "[[rules]]\nid = \"naming\"\nkind = \"name\"\nfrom = \"**\"\ntype = \"class\"\npattern = \"[A-Z].*\"\n"
        "[[rules]]\nid = \"broken\"\nkind = \"name\"\npattern = \"(\"\n");
    const std::vector<xdraft::check::Finding> findings = findings_of(project,
        {add("ui/View", "class"), add("core/store", "class"), link("core/store", "depends", "ui/View")});

    EXPECT_TRUE(has(findings, "layer"));
    EXPECT_TRUE(has(findings, "name"));
    EXPECT_TRUE(has(findings, "invalid-rule"));
}

TEST(Checks, AskForTheExitOfARecursion)
{
    const xdraft::test::Project project({"functional"});

    EXPECT_TRUE(has(findings_of(project, {add("f", "function"), link("f", "calls", "f")}), "recursion"));
    EXPECT_FALSE(has(findings_of(project, {{"op", "set"}, {"id", "f"}, {"fields", {{"exit", "n == 0"}}}}), "recursion"));
}

TEST(Checks, CountAndListTheFindings)
{
    const std::vector<xdraft::check::Finding> findings = {
        {"error", "layer", "a", "bad", {}},
        {"info", "orphan", "b", "linked to nothing", {}},
    };

    EXPECT_EQ(xdraft::check::count_of(findings, "error"), 1U);
    EXPECT_NE(xdraft::check::findings_text(findings).find("1 error(s), 0 warning(s), 1 info(s)"), std::string::npos);
    EXPECT_EQ(xdraft::check::to_value(findings).size(), 2U);
}
