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
##  @file view.hpp

File Description:
##  Boxes, frames and edges of a design or of a map, computed once for every node editor
\**************************************************************/

#ifndef VIEW_H
    #define VIEW_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Elements, Positions, Value
    #include "../check/CheckType.hpp"   // xdraft::check::Finding
    #include "../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include "ViewType.hpp"             // xdraft::view::View
    #include <string_view>              // std::string_view
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::view { // namespace start

// `fixed`: positions the user gave, the other elements are placed automatically
xdraft::view::View build_view(const xdraft::model::Elements& elements, const xdraft::model::Positions& fixed,
    const xdraft::pack::PackSet& packs, const std::vector<xdraft::check::Finding>& findings);
// Positions to keep when `id` is moved: its own, or the ones of everything a module holds
xdraft::model::Positions moved(const xdraft::view::View& view, std::string_view id, const double dx, const double dy);
xdraft::model::Value to_value(const xdraft::view::View& view);
// Where the line from the center of `area` to `to` leaves it: the ends of the edges
xdraft::view::Point border_of(const xdraft::view::Rect& area, const xdraft::view::Point& to);

} // namespace end

#endif /* VIEW_H */
