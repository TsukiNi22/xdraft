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
##  @file extract.hpp

File Description:
##  The declarations of each language, from its parsed tree
\**************************************************************/

//@

#ifndef EXTRACT_H
    #define EXTRACT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ScanType.hpp"   // xdraft::scan::ParsedFile, Reference
    #include "syntax.hpp"     // xdraft::scan::Node
    #include <string_view>    // std::string_view
    #include <string>         // std::string
    #include <vector>         // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::scan { // namespace start

/* shared */
void refer(std::vector<xdraft::scan::Reference>& references, std::string_view name, std::string_view how); // each once
// Each name of a type written in a part of the tree
void refer_types(std::vector<xdraft::scan::Reference>& references, const xdraft::scan::Node& node, std::string_view how);
// Each function called in a body: `node_type` is the node of a call, its function in the field "function"
void refer_calls(std::vector<xdraft::scan::Reference>& references, const xdraft::scan::Node& body, std::string_view node_type);

/* languages: `file.declarations`, `additions` and `includes` are filled from the root of the tree */
void extract_c_family(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file);
void extract_python(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file);
void extract_rust(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file);
void extract_script(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file); // javascript and typescript

} // namespace end

#endif /* EXTRACT_H */
