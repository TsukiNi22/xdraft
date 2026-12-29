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
##  @file WebService.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/web/WebService.hpp"
#include "xdraft/core/scan/Scanner.hpp"
#include "support/Project.hpp"
#include <fstream>

using xdraft::test::add;

static xdraft::web::WebService service_of(const xdraft::test::Project& project)
{
    return xdraft::web::WebService(project.folder, project.sandbox.path("trust.json"), project.sandbox.path("settings.toml"), project.runtime);
}

static xdraft::model::Value edit_of(const xdraft::model::Value& op)
{
    return {{"action", "edit"}, {"ops", op}};
}

TEST(WebService, SendsTheStateOnlyWhenSomethingChanged)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service = service_of(project);
    const xdraft::model::Value first = service.state(0);
    const std::uint64_t revision = first.at("revision").get<std::uint64_t>();

    EXPECT_TRUE(first.contains("view"));
    EXPECT_EQ(first.at("name"), "shop");
    EXPECT_FALSE(service.state(revision).contains("view"));

    EXPECT_EQ(service.act(edit_of(add("A", "class"))).at("changed"), true);
    const xdraft::model::Value next = service.state(revision);
    EXPECT_EQ(next.at("tree").size(), 1U);
    EXPECT_EQ(next.at("canUndo"), true);
}

TEST(WebService, EditsUndoesAndDescribesAnElement)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service = service_of(project);

    (void)service.act(edit_of(add("A", "class")));
    (void)service.act({{"action", "member"}, {"id", "A"}, {"declaration", "+ total(tax: f32): f32"}});
    const xdraft::model::Value element = service.act({{"action", "element"}, {"id", "A"}});

    ASSERT_EQ(element.at("members").size(), 1U);
    EXPECT_EQ(element.at("members").at(0).at("name"), "total");
    EXPECT_EQ(element.at("members").at(0).at("params"), xdraft::model::Value::array({"f32"}));
    EXPECT_EQ(service.act({{"action", "search"}, {"text", "total"}}).at("ids"), xdraft::model::Value::array({"A"}));
    EXPECT_EQ(service.act({{"action", "undo"}}).at("done"), true);
}

TEST(WebService, KeepsTheTheme)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service = service_of(project);

    EXPECT_EQ(service.setup().at("theme"), "system");
    (void)service.act({{"action", "theme"}, {"mode", "dark"}});
    EXPECT_EQ(service_of(project).setup().at("theme"), "dark");
    EXPECT_CODE(service.act({{"action", "theme"}, {"mode", "pink"}}), InvalidArgument);
}

TEST(WebService, RefusesWhatItCannotDo)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service = service_of(project);

    EXPECT_CODE(service.act({{"action", "explode"}}), InvalidArgument);
    EXPECT_CODE(service.act({{"action", "element"}, {"id", "Nobody"}}), UnknownId);
    EXPECT_CODE(service.act({{"action", "edit"}}), InvalidArgument);
    (void)service.act({{"action", "map"}, {"map", true}});
    EXPECT_CODE(service.act(edit_of(add("A", "class"))), InvalidAction);
}

TEST(WebService, ScansAndAcceptsGaps)
{
    const xdraft::test::Project project;
    std::filesystem::create_directories(project.sandbox.path("code") / "app");
    std::ofstream(project.sandbox.path("code") / "app" / "models.py", std::ios::binary) << "class Item:\n    pass\n";
    xdraft::model::Workspace workspace = project.workspace();
    (void)xdraft::scan::link_project(workspace, project.sandbox.path("code"));
    xdraft::web::WebService service = service_of(project);

    EXPECT_NE(service.act({{"action", "scan"}}).at("text").get<std::string>().find("1 file(s)"), std::string::npos);
    ASSERT_EQ(service.state(0).at("gaps").size(), 1U);
    const xdraft::model::Value id = service.state(0).at("gaps").at(0).at("id");
    EXPECT_EQ(service.act({{"action", "accept-gaps"}, {"ids", xdraft::model::Value::array({id})}}).at("changed"), true);
    EXPECT_TRUE(service.state(0).at("gaps").empty());
    EXPECT_CODE(service.act({{"action", "accept-gaps"}, {"ids", "not an array"}}), InvalidArgument);
}

TEST(WebService, AppliesARequestSentTwiceOnce)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service = service_of(project);
    xdraft::model::Value request = edit_of(add("A", "class"));
    request["request"] = "page-1";

    EXPECT_EQ(service.act(request).at("changed"), true);
    EXPECT_EQ(service.act(request).at("changed"), true); // the first answer, not "already there"
    EXPECT_EQ(service.act({{"action", "undo"}}).at("done"), true);
    EXPECT_TRUE(service.state(0).at("tree").empty());
}

TEST(WebService, RefusesAChangeOfWhatSomeoneElseChanged)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service = service_of(project);
    (void)service.act(edit_of(add("A", "class")));
    xdraft::model::Value request = edit_of({{"op", "set"}, {"id", "A"}, {"summary", "mine"}});
    request["was"] = {{"id", "A"}, {"summary", ""}};

    (void)project.workspace().edit({{"op", "set"}, {"id", "A"}, {"summary", "theirs"}}, "other");
    EXPECT_CODE(service.act(request), InvalidAction);
    EXPECT_EQ(service.act({{"action", "element"}, {"id", "A"}}).at("summary"), "theirs");

    request["was"]["summary"] = "theirs";
    EXPECT_EQ(service.act(request).at("changed"), true);
}

TEST(WebService, KeepsEveryByteOfALongText)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service = service_of(project);
    const std::string piece = "a \xc3\xa9\xe2\x82\xac\xf0\x9f\x8e\xa8 e\xcc\x81\n"; // accents, euro, 4 bytes, combining

    (void)service.act(edit_of(add("A", "class")));
    for (const std::size_t size: {1U, 4095U, 4097U, 1U << 16U, 1U << 20U}) {
        std::string summary;
        while (summary.size() < size) summary += piece;
        (void)service.act(edit_of({{"op", "set"}, {"id", "A"}, {"summary", summary}}));
        EXPECT_EQ(service_of(project).act({{"action", "element"}, {"id", "A"}}).at("summary"), summary) << size;
    }
}

TEST(WebService, AddsAnElementWhereAskedAndReplacesAMember)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service = service_of(project);
    xdraft::model::Value request = edit_of(add("A", "class"));
    request["at"] = {{"id", "A"}, {"x", 500}, {"y", 300}};

    (void)service.act(request);
    EXPECT_EQ(project.workspace().project().layout.at("design").at("A").x, 500);
    (void)service.act({{"action", "member"}, {"id", "A"}, {"declaration", "+ total(): f32"}});
    (void)service.act({{"action", "member"}, {"id", "A"}, {"declaration", "+ sum(): f32"},
        {"replaces", {{"name", "total"}, {"params", xdraft::model::Value::array()}}}});

    const xdraft::model::Value members = service.act({{"action", "element"}, {"id", "A"}}).at("members");
    ASSERT_EQ(members.size(), 1U);
    EXPECT_EQ(members.at(0).at("name"), "sum");
}
