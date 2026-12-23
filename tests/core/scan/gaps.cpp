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
##  @file gaps.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/scan/gaps.hpp"
#include "support/Project.hpp"
#include <algorithm>

using xdraft::test::add;

static xdraft::model::Element element_of(const std::string& id, const std::string& kind)
{
    xdraft::model::Element element;

    element.id = id;
    element.kind = kind;
    return element;
}

// The design has A, the code has B
static xdraft::model::Workspace apart(const xdraft::test::Project& project)
{
    xdraft::model::Workspace workspace = project.workspace();
    xdraft::model::Elements map;

    (void)workspace.edit(add("A", "class"), "test");
    map.emplace("B", element_of("B", "class"));
    (void)workspace.replaceMap(map, "test");
    return workspace;
}

static std::vector<std::string> ids_of(const xdraft::model::Workspace& workspace)
{
    const xdraft::pack::PackSet packs(workspace.project().config.packs, {});
    std::vector<std::string> ids;

    for (const xdraft::scan::Gap& gap: xdraft::scan::gaps_of(workspace.project(), packs))
        ids.push_back(xdraft::scan::id_of(gap));
    return ids;
}

TEST(Gaps, AreNoneBeforeAScan)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit(add("A", "class"), "test");
    EXPECT_TRUE(ids_of(workspace).empty());
}

TEST(Gaps, NameWhatOneSideOnlyHas)
{
    const xdraft::test::Project project;
    const std::vector<std::string> ids = ids_of(apart(project));

    EXPECT_EQ(ids.size(), 2U);
    EXPECT_NE(std::ranges::find(ids, "missing_in_code:A"), ids.end());
    EXPECT_NE(std::ranges::find(ids, "not_in_design:B"), ids.end());
}

TEST(Gaps, AcceptedOnesBringTheDesignToTheCode)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = apart(project);
    const xdraft::pack::PackSet packs(workspace.project().config.packs, {});

    (void)workspace.edit(xdraft::scan::accept_operations(workspace.project(), packs,
        {"missing_in_code:A", "not_in_design:B"}), "test");
    EXPECT_TRUE(workspace.project().design.contains("B"));
    EXPECT_FALSE(workspace.project().design.contains("A"));
    EXPECT_TRUE(ids_of(workspace).empty());
}

TEST(Gaps, AnUnknownOneIsRefused)
{
    const xdraft::test::Project project;
    const xdraft::model::Workspace workspace = apart(project);
    const xdraft::pack::PackSet packs(workspace.project().config.packs, {});

    EXPECT_CODE(xdraft::scan::accept_operations(workspace.project(), packs, {"not_in_design:C"}), UnknownId);
}
