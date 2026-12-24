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
##  @file run.hpp

File Description:
##  The web editor: one project served on the loopback, or on the local network
\**************************************************************/

#ifndef WEB_RUN_H
    #define WEB_RUN_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <filesystem>   // std::filesystem::path
    #include <cstdint>      // std::uint16_t
    #include <ostream>      // std::ostream

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::web { // namespace start

// Until SIGINT / SIGTERM. `port` 0: any free one (XDRAFT_LAN_PORT with `lan`). The link to open is written on `output`.
// `lan`: open to the local network over TLS, phones pair with the code written there. `confirm`: a new device also
// needs a yes on this terminal, refused when there is none
int run_editor(const std::filesystem::path& project, const std::filesystem::path& trustFile, const std::uint16_t port,
    std::ostream& output, const bool lan = false, const bool confirm = true, const std::filesystem::path& runtime = {});

} // namespace end

#endif /* WEB_RUN_H */
