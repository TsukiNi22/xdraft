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
##  @file layout.hpp

File Description:
##  Automatic placement of the nodes, shared by every editor and by the image exports
\**************************************************************/

#ifndef LAYOUT_H
    #define LAYOUT_H

    //----------------------------------------------------------------//
    /* DEFINE */
    #define NODE_WIDTH 220.0 // size of a node in layout units (pixels at zoom 1)
    #define NODE_HEADER 44.0
    #define NODE_ROW 18.0 // one member
    #define NODE_ROWS 12 // members shown, the others are counted
    #define NODE_GAP_X 80.0
    #define NODE_GAP_Y 28.0

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Elements, Positions

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::model { // namespace start

double node_height(const xdraft::model::Element& element);
/*
 * Positions of every element but the modules (drawn around their content). The ones of `fixed` are kept,
 * the others are set in columns, an element left of what it depends on, below the fixed ones
*/
xdraft::model::Positions auto_layout(const xdraft::model::Elements& elements, const xdraft::model::Positions& fixed);

} // namespace end

#endif /* LAYOUT_H */
