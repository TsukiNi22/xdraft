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
##  @file api.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/web/api.hpp"
#include "support/Project.hpp"

static constexpr std::uint16_t PORT = 8000;

static x::net::Request request_of(const std::string& method, const std::string& path, const std::string& session,
    const std::string& body = "")
{
    x::net::Request request;

    request.method = method;
    request.path = path;
    request.body = body;
    request.headers = {{"host", "127.0.0.1:8000"}, {"cookie", "xdraft-session=" + session}};
    if (method == "POST") request.headers["origin"] = "http://127.0.0.1:8000";
    return request;
}

TEST(WebApi, AnswersOnlyTheSessionOfTheLink)
{
    const xdraft::test::Project project;
    xdraft::web::WebService service(project.folder, project.sandbox.path("trust.json"), project.sandbox.path("settings.toml"), project.runtime);
    x::net::Access access("xdraft-session");

    access.bind(PORT);
    const std::string session = access.redeem(access.issueTicket()).value_or("");

    EXPECT_EQ(xdraft::web::api_answer(access, service, request_of("GET", "/api/setup", session)).status, 200);
    EXPECT_EQ(xdraft::web::api_answer(access, service, request_of("GET", "/api/setup", "guess")).status, 403);
    EXPECT_EQ(xdraft::web::api_answer(access, service, request_of("POST", "/api/action", session, "[1]")).status, 400);
    EXPECT_EQ(xdraft::web::api_answer(access, service, request_of("POST", "/api/action", session, R"({"action":"nope"})")).status, 400);
    EXPECT_EQ(xdraft::web::api_answer(access, service, request_of("POST", "/api/action", session, R"({"action":"map","map":3})")).status, 400);
    EXPECT_EQ(xdraft::web::api_answer(access, service, request_of("GET", "/api/other", session)).status, 404);
}

TEST(WebApi, GivesTheSessionOnce)
{
    x::net::Access access("xdraft-session");
    x::web::Assets assets;
    x::net::Request request = request_of("GET", "/", "");

    access.bind(PORT);
    request.query = "ticket=" + access.issueTicket();
    EXPECT_EQ(xdraft::web::page_answer(access, assets, request).status, 303);
    EXPECT_EQ(xdraft::web::page_answer(access, assets, request).status, 403);
}
