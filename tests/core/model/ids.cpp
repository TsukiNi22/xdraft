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
##  @file ids.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/ids.hpp"
#include "support/Project.hpp"

TEST(Ids, AcceptsSegmentsOfAName)
{
    EXPECT_TRUE(xdraft::model::valid_id("core/model/Store"));
    EXPECT_TRUE(xdraft::model::valid_name("_private.v2+x~y-z"));
    EXPECT_TRUE(xdraft::model::valid_name(std::string(64, 'a')));
}

TEST(Ids, RefusesWhatIsNotAFileName)
{
    EXPECT_FALSE(xdraft::model::valid_name(""));
    EXPECT_FALSE(xdraft::model::valid_name("_module"));
    EXPECT_FALSE(xdraft::model::valid_name("name."));
    EXPECT_FALSE(xdraft::model::valid_name("1st"));
    EXPECT_FALSE(xdraft::model::valid_name("a b"));
    EXPECT_FALSE(xdraft::model::valid_name("con"));
    EXPECT_FALSE(xdraft::model::valid_name(std::string(65, 'a')));
    EXPECT_FALSE(xdraft::model::valid_id("core//Store"));
    EXPECT_FALSE(xdraft::model::valid_id("../Store"));
    EXPECT_FALSE(xdraft::model::valid_id("/Store"));
    EXPECT_CODE((xdraft::model::check_id("a/../b"), 0), InvalidArgument);
}

TEST(Ids, SplitsAnId)
{
    EXPECT_EQ(xdraft::model::module_of("a/b/C"), "a/b");
    EXPECT_EQ(xdraft::model::name_of("a/b/C"), "C");
    EXPECT_EQ(xdraft::model::top_module("a/b"), "a");
    EXPECT_EQ(xdraft::model::top_module("a"), "");
    EXPECT_TRUE(xdraft::model::is_under("a/b", ""));
}

TEST(Ids, MatchesGlobs)
{
    EXPECT_TRUE(xdraft::model::glob_match("core/*", "core/Store"));
    EXPECT_FALSE(xdraft::model::glob_match("core/*", "core/model/Store"));
    EXPECT_TRUE(xdraft::model::glob_match("core/**", "core/model/Store"));
    EXPECT_TRUE(xdraft::model::glob_match("core/**", "core"));
    EXPECT_FALSE(xdraft::model::glob_match("ui/**", "core/Store"));
}

TEST(Ids, SortsAModuleBeforeItsNeighbours)
{
    EXPECT_TRUE(xdraft::model::id_before("a/b", "a-b"));
    EXPECT_FALSE(xdraft::model::id_before("a-b", "a/b"));
}
