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
##  The web editor: one project served on the loopback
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

// Until SIGINT / SIGTERM. `port` 0: any free one. The link to open is written on `output`
int run_editor(const std::filesystem::path& project, const std::filesystem::path& trustFile, const std::uint16_t port,
    std::ostream& output, const std::filesystem::path& runtime = {});

} // namespace end

#endif /* WEB_RUN_H */
