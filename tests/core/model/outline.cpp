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
##  @file outline.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/outline.hpp"
#include "support/Project.hpp"

TEST(Outline, MatchesTheTextOfAnElementWhateverItsCase)
{
    xdraft::model::Element element;

    element.id = "shop/Cart";
    element.summary = "Items to pay";
    element.tags = {"sales"};
    element.members.push_back({.name = "total", .kind = "method", .type = "int", .visibility = "public",
        .summary = "", .exit = "", .params = {}, .isAbstract = false, .isStatic = false});

    EXPECT_TRUE(xdraft::model::matches_text(element, "cart"));
    EXPECT_TRUE(xdraft::model::matches_text(element, "PAY"));
    EXPECT_TRUE(xdraft::model::matches_text(element, "Sales"));
    EXPECT_TRUE(xdraft::model::matches_text(element, "total"));
    EXPECT_TRUE(xdraft::model::matches_text(element, ""));
    EXPECT_FALSE(xdraft::model::matches_text(element, "invoice"));
}
