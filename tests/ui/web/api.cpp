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
#include <x/security/pairing/code.hpp>
#include <x/net/socket/IpAddress.hpp>
#include <sstream>
#include <string>
#include <chrono>

static constexpr std::uint16_t PORT = 8000;

static x::net::Request request_of(const std::string& method, const std::string& path, const std::string& session,
    const std::string& body = "", const std::string& peer = "127.0.0.1")
{
    x::net::Request request;

    request.method = method;
    request.path = path;
    request.body = body;
    request.peer = x::net::IpAddress::parse(peer).value();
    request.headers = {{"host", "127.0.0.1:8000"}, {"cookie", "xdraft-session=" + session}};
    if (method == "POST") request.headers["origin"] = "http://127.0.0.1:8000";
    return request;
}

// The POST of the pairing page
static x::net::Request pairing_of(const std::string& code, const std::string& address = "192.0.2.7")
{
    x::net::Request request = request_of("POST", "/pair", "", xdraft::model::Value{{"code", code}}.dump(), address);

    request.headers["origin"] = "https://127.0.0.1:8000";
    return request;
}

static std::string header_of(const x::net::Response& response, const std::string& name)
{
    for (const auto &[header, value]: response.headers)
        if (header == name) return value;
    return "";
}

// The last app link told on the terminal
static std::string link_of(const std::string& told)
{
    const std::size_t start = told.rfind("xdraft://");

    if (start == std::string::npos) return "";
    return told.substr(start, told.find('\n', start) - start);
}

// A server open to the network, without network nor certificate: open() is not called
class WebLan: public testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        std::chrono::system_clock::time_point _now = std::chrono::system_clock::now();
        std::ostringstream _output;
        xdraft::web::Lan _lan{this->_sandbox.path("lan"), {"192.0.2.1"}, this->_output, [this]() {return this->_now;}};
        x::net::Access _access{"xdraft-session"};

        // ------------ Function ---------- //
        // The status of the answer to a code sent by the pairing page
        _nodiscard inline int pair(const std::string& code, const std::string& address = "192.0.2.7") {return xdraft::web::pair_answer(this->_access, this->_lan, pairing_of(code, address)).status;};

        // ---------- Constructor --------- //
        WebLan(void) {this->_access.bind(PORT, "https");};
};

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

TEST_F(WebLan, PairsOnePhoneWithTheShownCode)
{
    const std::string code = this->_lan.code();
    const x::net::Response paired = xdraft::web::pair_answer(this->_access, this->_lan, pairing_of(code));

    EXPECT_EQ(paired.status, 200);
    EXPECT_TRUE(this->_access.hasSession(header_of(paired, "Set-Cookie")));
    EXPECT_NE(this->_lan.code(), code); // one code, one phone
    EXPECT_EQ(this->pair(code, "192.0.2.8"), 403);
}

TEST_F(WebLan, LeavesTheLinkOfTheStartToThisComputerAfterAPairing)
{
    x::web::Assets assets;
    x::net::Request local = request_of("GET", "/", "");

    local.query = "ticket=" + this->_access.issueTicket();
    EXPECT_EQ(this->pair(this->_lan.code()), 200);
    EXPECT_EQ(xdraft::web::page_answer(this->_access, assets, local, true).status, 303);
}

TEST_F(WebLan, ReplacesTheCodeAfterTooManyTriesOfAllAddresses)
{
    const std::string code = this->_lan.code();

    for (std::size_t i = 0; i < XDRAFT_PAIRING_TRIES; ++i)
        EXPECT_EQ(this->pair("000000000000", "192.0.2." + std::to_string(10 + i)), 403);
    EXPECT_NE(this->_lan.code(), code);
    EXPECT_EQ(this->pair(code), 403);
    EXPECT_EQ(this->pair(this->_lan.code()), 200);
}

TEST_F(WebLan, BansTheAddressOfTooManyTries)
{
    for (std::size_t i = 0; i < XDRAFT_PAIRING_TRIES; ++i)
        EXPECT_EQ(this->pair("000000000000"), 403);
    const std::string code = this->_lan.code();

    for (std::size_t i = 0; i < XDRAFT_PAIRING_TRIES; ++i)
        EXPECT_EQ(this->pair(code), 403); // even the right code
    EXPECT_EQ(this->_lan.code(), code); // a banned address changes nothing
    EXPECT_EQ(this->pair(code, "192.0.2.8"), 200);
    this->_now += std::chrono::seconds(XDRAFT_PAIRING_BAN + 1);
    this->_lan.refresh(); // the code expired too
    EXPECT_EQ(this->pair(this->_lan.code()), 200);
}

TEST_F(WebLan, ReplacesTheCodeAfterItsLife)
{
    const std::string code = this->_lan.code();

    this->_now += std::chrono::seconds(XDRAFT_PAIRING_LIFE - 1);
    this->_lan.refresh();
    EXPECT_EQ(this->_lan.code(), code);
    this->_now += std::chrono::seconds(2);
    EXPECT_EQ(this->pair(code), 403); // not replaced by refresh() yet: the try does it
    EXPECT_NE(this->_lan.code(), code);
}

TEST_F(WebLan, TakesACodeFromThePairingPageOnly)
{
    const std::string code = this->_lan.code();
    x::web::Assets assets;
    x::net::Request request = request_of("GET", "/", "", "", "192.0.2.7");

    request.query = "code=" + code;
    EXPECT_EQ(header_of(xdraft::web::page_answer(this->_access, assets, request, true), "Set-Cookie"), "");

    x::net::Request elsewhere = pairing_of(code);
    elsewhere.headers["origin"] = "https://example.org";
    EXPECT_EQ(xdraft::web::pair_answer(this->_access, this->_lan, elsewhere).status, 403);
    x::net::Request broken = pairing_of(code);
    broken.body = "code=" + code;
    EXPECT_EQ(xdraft::web::pair_answer(this->_access, this->_lan, broken).status, 400);
    EXPECT_EQ(this->_lan.code(), code);
}

TEST_F(WebLan, ShowsAnUnpairedClientThePairingPageOnly)
{
    const auto write = [this](const std::string& name, const std::string& content) { // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        std::ofstream(this->_sandbox.path("page") / name) << content;
    };
    x::web::Assets assets;

    std::filesystem::create_directories(this->_sandbox.path("page"));
    write("index.html", "editor");
    write("app.js", "editor code");
    write("pair.html", "pairing");
    write("pair.js", "pairing code");
    assets.addLibrary();
    assets.setFolder(this->_sandbox.path("page"));

    const auto get = [this, &assets](const std::string& path, const std::string& session) { // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        return xdraft::web::page_answer(this->_access, assets, request_of("GET", path, session, "", "192.0.2.7"), true);
    };

    EXPECT_EQ(get("/", "").body, "pairing");
    EXPECT_EQ(get("/pair.js", "").status, 200);
    EXPECT_EQ(get("/x/x.js", "").status, 200);
    EXPECT_EQ(get("/x/x.css", "").status, 200);
    for (const std::string path: {"/index.html", "/app.js", "/pair.html", "/x/other.js", "/nothing"})
        EXPECT_EQ(get(path, "").status, 403) << path;

    const std::string session = this->_access.redeem(this->_access.issueTicket()).value_or("");
    EXPECT_EQ(get("/", session).body, "editor");
    EXPECT_EQ(get("/app.js", session).status, 200);
}

TEST_F(WebLan, KeepsTheLinkOfTheStartForThisComputer)
{
    x::web::Assets assets;
    x::net::Request network = request_of("GET", "/", "", "", "192.0.2.7");
    x::net::Request local = request_of("GET", "/", "");

    network.query = local.query = "ticket=" + this->_access.issueTicket();
    EXPECT_NE(xdraft::web::page_answer(this->_access, assets, network, true).status, 303);
    EXPECT_EQ(xdraft::web::page_answer(this->_access, assets, local, true).status, 303);
}

TEST_F(WebLan, PutsTheCodeInTheAppLinkOnly)
{
    (void)this->_lan.open(); // the certificate, made in the sandbox
    this->_lan.announce(this->_access, XDRAFT_LAN_PORT);

    const std::string told = this->_output.str();
    const std::string code = x::security::normalize_code(this->_lan.code());
    const std::string link = link_of(told);

    EXPECT_NE(link.find("?fp="), std::string::npos);
    EXPECT_TRUE(link.ends_with("&code=" + code)) << link;
    for (std::size_t start = told.find("https://"); start != std::string::npos; start = told.find("https://", start + 1))
        EXPECT_EQ(told.substr(start, told.find('\n', start) - start).find(code), std::string::npos);
}

TEST_F(WebLan, RefreshesTheAppLinkWithEveryNewCode)
{
    (void)this->_lan.open();
    this->_lan.announce(this->_access, XDRAFT_LAN_PORT);

    const std::string first = link_of(this->_output.str());

    EXPECT_EQ(this->pair(first.substr(first.rfind('=') + 1)), 200); // the code of the link, as the application sends it

    const std::string second = link_of(this->_output.str());

    EXPECT_NE(second, first);
    EXPECT_TRUE(second.ends_with("&code=" + x::security::normalize_code(this->_lan.code()))) << second;

    this->_now += std::chrono::seconds(XDRAFT_PAIRING_LIFE + 1);
    this->_lan.refresh();

    const std::string third = link_of(this->_output.str());

    EXPECT_NE(third, second);
    EXPECT_TRUE(third.ends_with("&code=" + x::security::normalize_code(this->_lan.code()))) << third;
}
