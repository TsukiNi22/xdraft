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
##  @file ExportType.hpp

File Description:
##  Formats a design or a map is exported to
\**************************************************************/

//@

#ifndef EXPORTTYPE_H
    #define EXPORTTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../../model/ModelType.hpp"   // xdraft::model::Elements, Positions
    #include "../../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include <string_view>                 // std::string_view

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::exports { // namespace start

enum class Format {Json, Xml, Mermaid, Dot, Svg, Tree, Png};

struct FormatInfo {
    xdraft::exports::Format format;
    std::string_view name; // of the command line and of the menus
    std::string_view extension;
};

// What is exported: one of the two views of a project
struct Subject {
    std::string_view project; // its name
    const xdraft::model::Elements& elements;
    const xdraft::model::Positions& positions;
    const xdraft::pack::PackSet& packs;
};

} // namespace end

#endif /* EXPORTTYPE_H */
