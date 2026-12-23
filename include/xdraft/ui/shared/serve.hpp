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
##  @file serve.hpp

File Description:
##  A server of xdraft runs until the user stops it
\**************************************************************/

#ifndef SERVE_H
    #define SERVE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <x/security/tls/Context.hpp> // x::security::Context
    #include <x/net/http/Server.hpp>      // x::net::Server, ServerOptions
    #include <x/net/loop/Loop.hpp>        // x::net::Loop
    #include <functional>                 // std::function
    #include <memory>                     // std::shared_ptr

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::ui { // namespace start

// Listens, starts the loop, calls `started`, then waits for SIGINT / SIGTERM and stops both.
// `tick` is called several times a second while waiting
void serve_until_stopped(x::net::Loop& loop, x::net::Server& server, const x::net::ServerOptions& options,
    const std::function<void(void)>& started, std::shared_ptr<x::security::Context> tls = nullptr,
    const std::function<void(void)>& tick = {});

} // namespace end

#endif /* SERVE_H */
