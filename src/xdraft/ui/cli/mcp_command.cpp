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
##  @file mcp_command.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/mcp/McpService.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include <x/app/paths/Paths.hpp>
#include <x/net/http/Server.hpp>
#include <x/net/loop/Loop.hpp>
#include <x/mcp/Server.hpp>
#include <x/mcp/http.hpp>
#include <csignal>
#include <chrono>
#include <thread>

static constexpr std::chrono::milliseconds STOP_POLL{200};
static volatile std::sig_atomic_t stopAsked = 0; // set by SIGINT / SIGTERM

static void ask_stop(const int)
{
    stopAsked = 1;
}

// Loopback only, every request with the token of the user
static void serve_http(const xdraft::cli::Session& session, xdraft::mcp::McpService& service)
{
    const std::filesystem::path tokenFile = x::app::Paths("xdraft").data() / "mcp-token";
    x::mcp::Server mcp(xdraft::mcp::McpService::info(), service.registry(), service.policy());
    x::net::Loop loop;
    x::net::Server http(loop);
    x::net::ServerOptions options;

    options.port = static_cast<std::uint16_t>(session.arguments.port);
    http.route("POST", "/mcp", x::mcp::http_handler(mcp, xdraft::mcp::http_token(tokenFile)));
    http.listen(options);
    (void)std::signal(SIGINT, ask_stop);
    (void)std::signal(SIGTERM, ask_stop);
    loop.start();
    // The token is not written: whoever may read the file may use it
    session.errors << "xdraft MCP on http://127.0.0.1:" << http.port() << "/mcp" << std::endl
        << "Authorization: Bearer <content of " << tokenFile.string() << ">" << std::endl;
    while (stopAsked == 0)
        std::this_thread::sleep_for(STOP_POLL);
    http.stop();
    loop.stop();
}

int xdraft::cli::mcp_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 0, 0, "mcp [--http] [--port N]");
    if (session.arguments.port > 65535)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "--port is at most 65535");

    xdraft::mcp::McpService service(xdraft::cli::project_folder(session), session.runtime);
    if (session.arguments.http) {
        serve_http(session, service);
        return 0;
    }
    // The standard output is the protocol: nothing else is written on it
    x::mcp::Server server(xdraft::mcp::McpService::info(), service.registry(), service.policy());
    return server.serve(session.input, session.output);
}
