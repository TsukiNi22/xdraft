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
##  @file assemble.hpp

File Description:
##  From the parsed files of a scan to the elements of the map, and the cycles of includes
\**************************************************************/

//@

#ifndef ASSEMBLE_H
    #define ASSEMBLE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Elements
    #include "../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include "ScanType.hpp"             // xdraft::scan::ParsedFile
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::scan { // namespace start

struct Assembled {
    xdraft::model::Elements elements;
    std::size_t unplaced = 0; // declarations of a kind that no loaded pack has, or methods of an unknown type
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// The id of an element is its module (folders without `strip`) and its name. Every file is given once
xdraft::scan::Assembled assemble(const std::vector<xdraft::scan::ParsedFile>& files, const std::vector<std::string>& strip,
    const xdraft::pack::PackSet& packs);
// Files that include or import each other, each cycle as a path that ends on its start
std::vector<std::vector<std::string>> include_cycles(const std::vector<xdraft::scan::ParsedFile>& files);

} // namespace end

#endif /* ASSEMBLE_H */
