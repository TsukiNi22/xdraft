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
#include <exception>
#include <charconv>
#include <string>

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

// To "/" with the cookie of a session, without one when the browser already has it
static x::net::Response redirect(const x::net::Access& access, const std::optional<std::string>& session, const bool secure)
{
    x::net::Response response = x::net::Response::text(303, "");

    response.headers = {{"Location", "/"}, {"Cache-Control", "no-store"}};
    if (session) response.headers.insert(response.headers.begin(), {"Set-Cookie", access.setCookie(*session, secure)});
    return response;
}

x::net::Response xdraft::web::page_answer(x::net::Access& access, const x::web::Assets& assets, const x::net::Request& request,
    xdraft::web::Lan* lan)
{
    if (!access.hostAllowed(request.header("host"))) return x::net::Response::error(403);

    const std::optional<std::string> ticket = request.parameter("ticket");
    const std::optional<std::string> code = lan ? request.parameter("code") : std::nullopt;

    if (code) {
        if (access.hasSession(request.header("cookie"))) return redirect(access, std::nullopt, true);
        if (!lan->pair(*code))
            return x::net::Response::text(403, "Wrong code: use the one `xdraft web --lan` shows now\n");
        // a ticket made and used at once: Access gives sessions for tickets only
        const std::optional<std::string> session = access.redeem(access.issueTicket());
        return redirect(access, session, true);
    }
    if (!ticket) return x::web::respond(assets, request);

    const std::optional<std::string> session = access.redeem(*ticket);
    if (!session)
        return x::net::Response::text(403, "This link was used or is too old: start `xdraft web` again\n");
    return redirect(access, session, lan != nullptr);
}
