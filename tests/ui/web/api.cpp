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
#include <sstream>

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

TEST(WebApi, PairsAPhoneWithTheCode)
{
    std::ostringstream output;
    xdraft::web::Lan lan({}, {"192.0.2.1"}, output); // no certificate: open() is not called
    x::net::Access access("xdraft-session");
    x::web::Assets assets;
    x::net::Request request = request_of("GET", "/", "");

    access.bind(PORT, "https");
    request.query = "code=000000000000";
    EXPECT_EQ(xdraft::web::page_answer(access, assets, request, &lan).status, 403);
    const std::string code = lan.code();
    request.query = "code=" + code;
    EXPECT_EQ(xdraft::web::page_answer(access, assets, request, &lan).status, 303);
    EXPECT_NE(lan.code(), code); // one code, one phone
    EXPECT_EQ(xdraft::web::page_answer(access, assets, request, &lan).status, 403);
}

TEST(WebApi, ChangesTheCodeAfterTooManyTries)
{
    std::ostringstream output;
    xdraft::web::Lan lan({}, {"192.0.2.1"}, output);
    const std::string code = lan.code();

    for (std::size_t i = 0; i < XDRAFT_PAIRING_TRIES; ++i)
        EXPECT_FALSE(lan.pair("000000000000"));
    EXPECT_NE(lan.code(), code);
}
