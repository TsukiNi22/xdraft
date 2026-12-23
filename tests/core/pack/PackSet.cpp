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
##  @file PackSet.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/pack/PackSet.hpp"
#include "support/Project.hpp"

// Every pack shipped with xdraft loads, with the packs it needs
TEST(PackSet, LoadsEveryBuiltinPack)
{
    for (const std::filesystem::path& folder: xdraft::pack::builtin_folders()) {
        for (const std::filesystem::path& file: xdraft::pack::pack_files(folder)) {
            const xdraft::pack::PackSet packs({file.stem().string()}, xdraft::pack::builtin_folders());
            EXPECT_TRUE(packs.problems().empty()) << file << ": " << (packs.problems().empty() ? "" : packs.problems().front());
        }
    }
}

TEST(PackSet, AlwaysHoldsTheBasePack)
{
    const xdraft::pack::PackSet packs({"object"}, xdraft::pack::builtin_folders());

    ASSERT_NE(packs.type("module"), nullptr);
    ASSERT_NE(packs.type("class"), nullptr);
    ASSERT_NE(packs.link("depends"), nullptr);
    EXPECT_EQ(packs.category("inherits"), "inheritance");
    EXPECT_EQ(packs.category("unknown"), "dependency");
    EXPECT_TRUE(packs.isBuiltin("string"));
    EXPECT_FALSE(packs.isBuiltin("Store"));
}

TEST(PackSet, TellsAMissingPack)
{
    const xdraft::pack::PackSet packs({"nothing"}, xdraft::pack::builtin_folders());

    ASSERT_EQ(packs.problems().size(), 1U);
    EXPECT_NE(packs.problems().front().find("nothing"), std::string::npos);
}

TEST(PackSet, PrefersThePackOfTheProject)
{
    const xdraft::test::Project project;

    project.write("packs/object.toml", "name = \"object\"\n[[types]]\nname = \"widget\"\n");
    const xdraft::pack::PackSet packs({"object"}, xdraft::pack::project_folders(project.folder));

    EXPECT_NE(packs.type("widget"), nullptr);
    EXPECT_EQ(packs.type("class"), nullptr);
}

TEST(PackSet, RefusesAScriptRuleInAPack)
{
    const xdraft::test::Project project;

    project.write("packs/evil.toml", "name = \"evil\"\n[[rules]]\nkind = \"script\"\nscript = \"x.py\"\n");
    EXPECT_CODE(xdraft::pack::load_pack(project.folder / "packs" / "evil.toml"), Parser);
}

TEST(PackSet, RefusesAWrongPack)
{
    const xdraft::test::Project project;

    project.write("packs/bad.toml", "name = \"bad\"\n[[links]]\nname = \"x\"\ncategory = \"magic\"\n");
    EXPECT_CODE(xdraft::pack::load_pack(project.folder / "packs" / "bad.toml"), Parser);
    EXPECT_CODE(xdraft::pack::load_pack(project.folder / "packs" / "missing.toml"), Read);
}

TEST(PackSet, ImportsAndExportsAPack)
{
    const xdraft::test::Project project;
    const std::filesystem::path file = project.sandbox.path("mine.toml");

    std::ofstream(file) << "name = \"mine\"\n[[types]]\nname = \"gadget\"\n";
    EXPECT_EQ(xdraft::pack::import_pack(project.folder, file, false), "mine");
    EXPECT_CODE(xdraft::pack::import_pack(project.folder, file, false), InvalidAction);
    EXPECT_EQ(xdraft::pack::import_pack(project.folder, file, true), "mine");

    const xdraft::pack::PackSet packs({"mine"}, xdraft::pack::project_folders(project.folder));
    const std::filesystem::path out = project.sandbox.path("out.toml");

    xdraft::pack::export_pack(packs, "mine", out);
    EXPECT_TRUE(std::filesystem::is_regular_file(out));
    EXPECT_CODE((xdraft::pack::export_pack(packs, "mine", out), 0), InvalidAction);
    EXPECT_CODE((xdraft::pack::export_pack(packs, "other", out), 0), UnknownId);
}

TEST(PackSet, WritesACustomPackThatLoads)
{
    const xdraft::test::Project project;
    const std::filesystem::path file = xdraft::pack::create_pack(project.folder, "game");

    EXPECT_EQ(xdraft::pack::load_pack(file).name, "game");
    const xdraft::pack::PackSet packs({"game"}, xdraft::pack::project_folders(project.folder));
    EXPECT_NE(packs.type("game_node"), nullptr);
    EXPECT_NE(packs.link("game_link"), nullptr);
    EXPECT_CODE((xdraft::pack::create_pack(project.folder, "game"), 0), InvalidAction);
    EXPECT_CODE((xdraft::pack::create_pack(project.folder, "../game"), 0), InvalidArgument);
    EXPECT_CODE((xdraft::pack::create_pack(project.folder, "base"), 0), InvalidArgument);
}

TEST(PackSet, ChangesTheListOfAProject)
{
    const std::vector<std::filesystem::path> folders = xdraft::pack::builtin_folders();
    const std::vector<std::string> one = xdraft::pack::enabled_packs({}, {"object"}, folders);

    EXPECT_EQ(one, std::vector<std::string>({"object"}));
    EXPECT_EQ(xdraft::pack::enabled_packs(one, {"object", "base"}, folders), one);
    EXPECT_CODE((xdraft::pack::enabled_packs(one, {"nothing"}, folders), 0), UnknownId);
    EXPECT_TRUE(xdraft::pack::disabled_pack(one, "object").empty());
    EXPECT_CODE((xdraft::pack::disabled_pack(one, "python"), 0), UnknownId);
}
