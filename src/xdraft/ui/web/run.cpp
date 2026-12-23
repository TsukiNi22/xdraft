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
##  @file run.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/shared/serve.hpp"
#include "xdraft/ui/web/api.hpp"
#include "xdraft/ui/web/Lan.hpp"
#include "xdraft/ui/web/run.hpp"
#include <x/app/paths/Paths.hpp>
#include <x/net/http/Access.hpp>
#include <x/net/http/Server.hpp>
#include <web_pack/app_pack.hpp>
#include <x/net/loop/Loop.hpp>
#include <functional>
#include <chrono>
#include <memory>
#include <string>

static constexpr std::chrono::minutes TICKET_LIFE{10}; // the link is opened by hand

int xdraft::web::run_editor(const std::filesystem::path& project, const std::filesystem::path& trustFile, const std::uint16_t port,
    std::ostream& output, const bool lan, const std::filesystem::path& runtime)
{
    xdraft::web::WebService service(project, trustFile, x::app::Paths("xdraft").config() / "settings.toml", runtime);
    x::net::Access access("xdraft-session", std::chrono::duration_cast<std::chrono::seconds>(TICKET_LIFE));
    x::web::Assets assets;
    x::net::Loop loop;
    x::net::Server server(loop);
    x::net::ServerOptions options;
    std::unique_ptr<xdraft::web::Lan> network;
    std::shared_ptr<x::security::Context> tls;
    const auto api = [&access, &service](const x::net::Request& request) {return xdraft::web::api_answer(access, service, request);}; // xstyle: ignore CPP-AUTO (a lambda has no type to write)
    std::function<void(void)> refresh; // of the pairing code, only with `lan`

    assets.add(xdraft::web::app_pack());
    assets.addLibrary();
    options.port = lan && port == 0 ? XDRAFT_LAN_PORT : port;
    if (lan) {
        network = std::make_unique<xdraft::web::Lan>(x::app::Paths("xdraft").data(), xdraft::web::lan_addresses(), output);
        tls = network->open();
        options.address = "0.0.0.0";
        refresh = [&network]() {network->refresh();};
        server.route("POST", "/pair", [&access, &network](const x::net::Request& request) {
            return xdraft::web::pair_answer(access, *network, request);
        });
    }
    server.route("GET", "/api/*", api);
    server.route("POST", "/api/*", api);
    server.fallback([&access, &assets, lan](const x::net::Request& request) {
        return xdraft::web::page_answer(access, assets, request, lan);
    });

    xdraft::ui::serve_until_stopped(loop, server, options, [&access, &server, &output, &network]() {
        const std::string scheme = network ? "https" : "http";

        access.bind(server.port(), scheme);
        output << "xdraft web editor: " << scheme << "://127.0.0.1:" << server.port() << "/?ticket=" << access.issueTicket()
            << std::endl << "The link works once. Ctrl+C stops the editor." << std::endl;
        if (network) network->announce(access, server.port());
    }, tls, refresh);
    return 0;
}
