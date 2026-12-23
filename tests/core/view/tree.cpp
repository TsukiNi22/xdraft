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
##  @file tree.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/view/tree.hpp"
#include "support/Project.hpp"

using xdraft::test::add;

TEST(Tree, ListsEveryModuleBeforeWhatItHolds)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit(xdraft::model::Value::array({add("shop/cart/Cart", "class"), add("Main", "class")}), "test");
    const std::vector<xdraft::view::TreeLine> lines = xdraft::view::tree_lines(workspace.project().design);

    ASSERT_EQ(lines.size(), 4U);
    EXPECT_EQ(lines[0].id, "Main");
    EXPECT_EQ(lines[1].id, "shop");
    EXPECT_EQ(lines[1].kind, "module");
    EXPECT_EQ(lines[2].id, "shop/cart");
    EXPECT_EQ(lines[2].depth, 1U);
    EXPECT_EQ(lines[3].name, "Cart");
    EXPECT_EQ(lines[3].depth, 2U);
}

TEST(Tree, OfNothingIsEmpty)
{
    EXPECT_TRUE(xdraft::view::tree_lines({}).empty());
}
