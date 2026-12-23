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
##  @file picture.hpp

File Description:
##  PNG of a view, drawn by the items of the node editor
\**************************************************************/

//@

#ifndef PICTURE_H
    #define PICTURE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../../core/view/ViewType.hpp"   // xdraft::view::View
    #include <filesystem>                     // std::filesystem::path

    //----------------------------------------------------------------//
    /* DEFINE */

    #define XDRAFT_PICTURE_SIDE 12000 // pixels of the longest side

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::gui { // namespace start

// Works with and without a window open. Throws Write
void write_png(const xdraft::view::View& view, const std::filesystem::path& file);

} // namespace end

#endif /* PICTURE_H */
