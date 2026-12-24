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

#include "xdraft/ui/web/api.hpp"
#include "xdraft/ui/web/Lan.hpp"
#include "xdraft/ui/web/run.hpp"
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/process/stop.hpp>
#include <x/app/paths/Paths.hpp>
#include <x/net/http/Access.hpp>
#include <x/net/http/Server.hpp>
#include <web_pack/app_pack.hpp>
#include <x/app/job/Worker.hpp>
#include <x/net/http/serve.hpp>
#include <x/net/loop/Loop.hpp>
#include <x/term/console.hpp>
#include <functional>
#include <chrono>
#include <memory>
#include <string>
#include <cctype>

static constexpr std::chrono::minutes TICKET_LIFE{10}; // the link is opened by hand
static constexpr std::chrono::milliseconds KEY_WAIT{100}; // then the stop and the time left are looked at

// The line typed at the question: y or yes then Enter accepts, anything else refuses
static xdraft::web::Answer read_answer(x::term::RawConsole& console, const std::chrono::seconds limit)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + limit;
    std::string typed;
    std::string line;

    while (std::chrono::steady_clock::now() < end) {
        if (x::app::wait_stop(std::chrono::milliseconds(0))) return xdraft::web::Answer::No; // the editor is stopping
        typed.clear();
        if (!console.read(typed, KEY_WAIT)) return xdraft::web::Answer::No; // the input ended
        for (const char key: typed) {
            if (key == '\r' || key == '\n') return line == "y" || line == "yes" ? xdraft::web::Answer::Yes : xdraft::web::Answer::No;
            if (key == '\x03') { // Ctrl+C is no signal in raw mode
                x::app::request_stop();
                return xdraft::web::Answer::No;
            }
            if ((key == '\x7f' || key == '\b') && !line.empty()) {
                line.pop_back();
                console.write("\b \b");
            } else if (std::isprint(static_cast<unsigned char>(key))) {
                line += static_cast<char>(std::tolower(static_cast<unsigned char>(key)));
                console.write(std::string_view(&key, 1));
            }
        }
    }
    return xdraft::web::Answer::Silent;
}

static xdraft::web::Answer ask_terminal(const xdraft::web::Newcomer& device, const std::chrono::seconds limit)
{
    x::term::RawConsole console;
    std::string before;

    // What was typed before the question never answers it
    do {
        before.clear();
        if (!console.read(before, std::chrono::milliseconds(0))) return xdraft::web::Answer::No;
    } while (!before.empty());

    console.write("\r\n" + device.name + " at " + device.address + " gave the code. Accept this new device? [y/N] ("
        + std::to_string(limit.count()) + " s) ");

    const xdraft::web::Answer answer = read_answer(console, limit);

    console.write(answer == xdraft::web::Answer::Yes ? "\r\naccepted\r\n" : "\r\nrefused\r\n");
    return answer;
}

int xdraft::web::run_editor(const std::filesystem::path& project, const std::filesystem::path& trustFile, const std::uint16_t port,
    std::ostream& output, const bool lan, const bool confirm, const std::filesystem::path& runtime)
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
    std::unique_ptr<x::app::Worker> pairing; // the yes is waited for off the loop. Last: ends before what it uses

    assets.add(xdraft::web::app_pack());
    assets.addLibrary();
    options.port = lan && port == 0 ? XDRAFT_LAN_PORT : port;
    if (lan) {
        const xdraft::web::Approver approver = x::term::is_terminal() ? xdraft::web::Approver{ask_terminal} : xdraft::web::Approver{};

        network = std::make_unique<xdraft::web::Lan>(x::app::Paths("xdraft").data(), xdraft::web::lan_addresses(), output,
            approver, confirm);
        pairing = std::make_unique<x::app::Worker>();
        if (confirm && !approver)
            output << "no terminal to ask: a new device is refused (start it from a terminal, or --no-confirm)" << std::endl;
        tls = network->open();
        options.address = "0.0.0.0";
        refresh = [&network]() {network->refresh();};
        server.filter([&network](const x::net::IpAddress& peer) {return network->accepts(peer);});
        server.routeAsync("POST", "/pair", [&access, &network, &pairing](const x::net::Request& request, x::net::Reply reply) {
            // While a question is open a try is refused at once
            if (network->asking()) return reply(xdraft::web::pair_answer(access, *network, request));
            pairing->post([&access, &network, request, reply]() {reply(xdraft::web::pair_answer(access, *network, request));});
        });
    }
    server.route("GET", "/api/*", api);
    server.route("POST", "/api/*", api);
    server.fallback([&access, &assets, lan](const x::net::Request& request) {
        return xdraft::web::page_answer(access, assets, request, lan);
    });

    x::net::serve_until_signal(loop, server, options, [&access, &server, &output, &network]() {
        const std::string scheme = network ? "https" : "http";

        access.bind(server.port(), scheme);
        output << "xdraft web editor: " << scheme << "://127.0.0.1:" << server.port() << "/?ticket=" << access.issueTicket()
            << std::endl << "The link works once. Ctrl+C stops the editor." << std::endl;
        if (network) network->announce(access, server.port());
    }, tls, refresh);
    return 0;
}
