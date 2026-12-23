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
##  @file McpService.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/proposals.hpp"
#include "xdraft/core/mcp/McpService.hpp"
#include "support/Project.hpp"

using xdraft::test::add;

// One tool call with the policy of the project
static x::mcp::ToolResult call(xdraft::mcp::McpService& service, const std::string& name, const xdraft::model::Value& arguments)
{
    x::mcp::Call request;

    request.arguments = arguments;
    return service.registry().call(name, request, service.policy());
}

static std::string text_of(const x::mcp::ToolResult& result)
{
    return result.content.at(0).value("text", "");
}

static void set_level(const xdraft::test::Project& project, const std::string& level)
{
    project.workspace().setSetting("mcp.level", level);
}

TEST(McpService, ProposesAndNeverAppliesByDefault)
{
    const xdraft::test::Project project;
    xdraft::mcp::McpService service(project.folder, project.runtime);
    const xdraft::model::Value ops = xdraft::model::Value::array({add("A", "class")});

    EXPECT_FALSE(call(service, "propose", {{"ops", ops}, {"summary", "add A"}}).failed);
    EXPECT_TRUE(call(service, "apply", {{"ops", ops}}).failed);
    EXPECT_EQ(xdraft::model::list_proposals(project.folder).size(), 1U);
    EXPECT_TRUE(project.workspace().project().design.empty());
}

TEST(McpService, AppliesAtTheWriteLevel)
{
    const xdraft::test::Project project;

    set_level(project, "write");
    xdraft::mcp::McpService service(project.folder, project.runtime);

    EXPECT_FALSE(call(service, "apply", {{"ops", xdraft::model::Value::array({add("A", "class")})}}).failed);
    EXPECT_TRUE(project.workspace().project().design.contains("A"));
    EXPECT_NE(text_of(call(service, "outline", xdraft::model::Value::object())).find("A: class"), std::string::npos);
    EXPECT_NE(text_of(call(service, "element", {{"id", "A"}})).find("A: class"), std::string::npos);
    EXPECT_TRUE(call(service, "element", {{"id", "B"}}).failed);
}

TEST(McpService, ReadsOnlyAtTheReadLevel)
{
    const xdraft::test::Project project;

    set_level(project, "read");
    xdraft::mcp::McpService service(project.folder, project.runtime);

    EXPECT_FALSE(call(service, "checks", xdraft::model::Value::object()).failed);
    EXPECT_FALSE(call(service, "packs", xdraft::model::Value::object()).failed);
    EXPECT_TRUE(call(service, "propose", {{"ops", xdraft::model::Value::array({add("A", "class")})}, {"summary", "a"}}).failed);
}

TEST(McpService, AnswersNothingAtTheNoneLevel)
{
    const xdraft::test::Project project;
    xdraft::mcp::McpService service(project.folder, project.runtime);

    // Lowered after the start of the server
    set_level(project, "none");
    EXPECT_TRUE(call(service, "outline", xdraft::model::Value::object()).failed);
}

TEST(McpService, KeepsTheTokenOfTheHttpServer)
{
    const x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("token");
    const std::string token = xdraft::mcp::http_token(file);

    EXPECT_GE(token.size(), 32U);
    EXPECT_EQ(xdraft::mcp::http_token(file), token);
}

TEST(McpService, ReadsTheGaps)
{
    const xdraft::test::Project project;
    set_level(project, "read");
    xdraft::model::Workspace workspace = project.workspace();
    xdraft::model::Element element;
    element.id = "B";
    element.kind = "class";

    xdraft::mcp::McpService before(project.folder, project.runtime);
    EXPECT_NE(text_of(call(before, "gaps", xdraft::model::Value::object())).find("no map"), std::string::npos);
    (void)workspace.replaceMap({{"B", element}}, "test");
    EXPECT_NE(text_of(call(before, "gaps", xdraft::model::Value::object())).find("not_in_design:B"), std::string::npos);
}
