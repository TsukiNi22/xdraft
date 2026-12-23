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
##  @file api.hpp

File Description:
##  The HTTP side of the web editor: who may call, and the answers
\**************************************************************/

#ifndef API_H
    #define API_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "WebService.hpp"            // xdraft::web::WebService
    #include "Lan.hpp"                   // xdraft::web::Lan
    #include <x/web/assets/Assets.hpp>   // x::web::Assets
    #include <x/net/http/Response.hpp>   // x::net::Response
    #include <x/net/http/Request.hpp>    // x::net::Request
    #include <x/net/http/Access.hpp>     // x::net::Access

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::web { // namespace start

// GET /api/setup, GET /api/state?since=N, POST /api/action. 403 without the session of the link
_nodiscard x::net::Response api_answer(const x::net::Access& access, xdraft::web::WebService& service, const x::net::Request& request);
// POST /pair {"code": "..."}: the cookie of a session for the client that sends the code shown on the terminal
_nodiscard x::net::Response pair_answer(x::net::Access& access, xdraft::web::Lan& lan, const x::net::Request& request);
// Every GET that is not the API: the link of the start gives the session cookie once, else the files of the page.
// With `lan`, that link works from this computer only and a client without a session gets the pairing page alone
_nodiscard x::net::Response page_answer(x::net::Access& access, const x::web::Assets& assets, const x::net::Request& request,
    const bool lan = false);

} // namespace end

#endif /* API_H */
