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
##  Entry of the Qt editor
\**************************************************************/

#ifndef GUI_RUN_H
    #define GUI_RUN_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include <filesystem>        // std::filesystem::path

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::gui { // namespace start

// Runs until the window is closed. `project`: empty, the window starts with none
_nodiscard int run_editor(const std::filesystem::path& project, const std::filesystem::path& trustFile,
    const std::filesystem::path& runtime = {});

} // namespace end

#endif /* GUI_RUN_H */
