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
##  @file serve.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/shared/serve.hpp"
#include <csignal>
#include <utility>
#include <chrono>
#include <thread>

static constexpr std::chrono::milliseconds STOP_POLL{200};
static volatile std::sig_atomic_t stopAsked = 0; // set by SIGINT / SIGTERM

static void ask_stop(const int)
{
    stopAsked = 1;
}

void xdraft::ui::serve_until_stopped(x::net::Loop& loop, x::net::Server& server, const x::net::ServerOptions& options,
    const std::function<void(void)>& started, std::shared_ptr<x::security::Context> tls,
    const std::function<void(void)>& tick)
{
    stopAsked = 0;
    server.listen(options, std::move(tls));
    (void)std::signal(SIGINT, ask_stop);
    (void)std::signal(SIGTERM, ask_stop);
    loop.start();
    started();
    while (stopAsked == 0) {
        std::this_thread::sleep_for(STOP_POLL);
        if (tick) tick();
    }
    server.stop();
    loop.stop();
}
