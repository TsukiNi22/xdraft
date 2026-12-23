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
##  @file tree.hpp

File Description:
##  The tree of the modules, the same in every editor
\**************************************************************/

#ifndef TREE_H
    #define TREE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Elements
    #include "ViewType.hpp"             // xdraft::view::TreeLine
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::view { // namespace start

// Parents first. The modules of an id that are not declared get a line too
std::vector<xdraft::view::TreeLine> tree_lines(const xdraft::model::Elements& elements);

} // namespace end

#endif /* TREE_H */
