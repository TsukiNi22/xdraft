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

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/ui/web/api.hpp"
#include <x/web/assets/serve.hpp>
#include <string_view>
#include <algorithm>
#include <exception>
#include <charconv>
#include <optional>
#include <utility>
#include <string>
#include <array>

// What a client without a session may read from a server open to the network
static constexpr std::array<std::string_view, 4> UNPAIRED_PATHS{"/", "/pair.js", "/x/x.css", "/x/x.js"};

// Kept by a device once accepted on this computer, sent to the pairing only
static constexpr std::string_view DEVICE_COOKIE = "xdraft-device";

// What the question on the terminal calls a client: fixed words, never its own text
static std::string device_of(std::string_view agent)
{
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 6> SYSTEMS{{{"Android", "Android browser"},
        {"iPhone", "iPhone browser"}, {"iPad", "iPad browser"}, {"Windows", "Windows browser"}, {"Mac OS", "Mac browser"},
        {"Linux", "Linux browser"}}};

    if (agent.find("Android") != std::string_view::npos && agent.find("; wv)") != std::string_view::npos) return "Android app";
    for (const auto &[token, name]: SYSTEMS)
        if (agent.find(token) != std::string_view::npos) return std::string(name);
    return "unknown device";
}

static x::net::Response failure(const int status, const std::string& message)
{
    return x::net::Response::json({{"error", message}}, status);
}

static std::uint64_t since_of(const x::net::Request& request)
{
    const std::string value = request.parameter("since").value_or("");
    std::uint64_t since = 0; // 0: never a revision, the whole state is sent

    (void)std::from_chars(value.data(), value.data() + value.size(), since);
    return since;
}

x::net::Response xdraft::web::api_answer(const x::net::Access& access, xdraft::web::WebService& service, const x::net::Request& request)
{
    if (!access.allows(request)) return failure(403, "open the link `xdraft web` printed");

    try {
        if (request.method == "GET" && request.path == "/api/setup") return x::net::Response::json(service.setup());
        if (request.method == "GET" && request.path == "/api/state") return x::net::Response::json(service.state(since_of(request)));
        if (request.method != "POST" || request.path != "/api/action") return failure(404, "no such request");

        const xdraft::model::Value body = xdraft::model::Value::parse(request.body, nullptr, false);
        if (!body.is_object()) return failure(400, "the body is not a JSON object");
        return x::net::Response::json(service.act(body));
    } catch (const utils::exception::IException& e) {
        return failure(400, std::string(e.info()));
    } catch (const std::exception& e) { // a value of the wrong type
        return failure(400, e.what());
    }
}

// To "/" with the cookie of a session
static x::net::Response redirect(const x::net::Access& access, const std::string& session, const bool secure)
{
    x::net::Response response = x::net::Response::text(303, "");

    response.headers = {{"Set-Cookie", access.setCookie(session, secure)}, {"Location", "/"}, {"Cache-Control", "no-store"}};
    return response;
}

// The pairing page and its files, nothing of the editor nor of the project
static x::net::Response unpaired_answer(const x::web::Assets& assets, const x::net::Request& request)
{
    if (std::ranges::find(UNPAIRED_PATHS, std::string_view(request.path)) == UNPAIRED_PATHS.end()) return x::net::Response::error(403);

    x::net::Request page = request;

    if (page.path == "/") page.path = "/pair.html";
    return x::web::respond(assets, page);
}

x::net::Response xdraft::web::pair_answer(x::net::Access& access, xdraft::web::Lan& lan, const x::net::Request& request)
{
    // The origin too: another site open in a browser can't try codes
    if (!access.hostAllowed(request.header("host")) || !access.originAllowed(request.header("origin")))
        return x::net::Response::error(403);

    const xdraft::model::Value body = xdraft::model::Value::parse(request.body, nullptr, false);
    if (!body.is_object() || !body.contains("code") || !body["code"].is_string())
        return failure(400, "the body is not {\"code\": \"...\"}");

    xdraft::web::Pairing pairing;

    try {
        pairing = lan.pair(body["code"].get<std::string>(), request.peer.text(), device_of(request.header("user-agent")),
            request.cookie(DEVICE_COOKIE));
        if (!pairing.refused.empty()) return failure(403, pairing.refused);
    } catch (const utils::exception::IException& e) { // a ban that could not be written
        return failure(500, std::string(e.info()));
    }

    // Authenticated here by the code and, for a new device, the yes of this computer: the pending link of the start stays usable
    const std::string session = access.openSession();
    if (session.empty()) return failure(500, "no session can be opened");

    x::net::Response response = x::net::Response::json({{"paired", true}});

    response.headers.emplace_back("Set-Cookie", access.setCookie(session, true));
    if (!pairing.device.empty())
        response.headers.emplace_back("Set-Cookie", std::string(DEVICE_COOKIE) + "=" + pairing.device
            + "; HttpOnly; SameSite=Strict; Path=/pair; Max-Age=31536000; Secure");
    response.headers.emplace_back("Cache-Control", "no-store");
    return response;
}

x::net::Response xdraft::web::page_answer(x::net::Access& access, const x::web::Assets& assets, const x::net::Request& request,
    const bool lan)
{
    if (!access.hostAllowed(request.header("host"))) return x::net::Response::error(403);

    const std::optional<std::string> ticket = request.path == "/" ? request.parameter("ticket") : std::nullopt;

    // The printed link is for this computer: a try from the network would use it up too
    if (ticket && (!lan || request.peer.isLoopback())) {
        const std::optional<std::string> session = access.redeem(*ticket);
        if (!session)
            return x::net::Response::text(403, "This link was used or is too old: start `xdraft web` again\n");
        return redirect(access, *session, lan);
    }
    if (lan && !access.hasSession(request.header("cookie"))) return unpaired_answer(assets, request);
    return x::web::respond(assets, request);
}
