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
##  @file Scanner.hpp

File Description:
##  The scan of the linked project of a project: the link, the map, what was found
\**************************************************************/

//@

#ifndef SCANNER_H
    #define SCANNER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/Workspace.hpp"   // xdraft::model::Workspace, Project, Value
    #include <string_view>              // std::string_view
    #include <filesystem>               // std::filesystem::path
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::scan { // namespace start

struct Report {
    std::size_t files = 0;
    std::size_t elements = 0;
    std::size_t changed = 0; // elements of the map that are new, gone or different
    std::size_t unplaced = 0; // declarations no loaded pack has a node for
    std::vector<std::string> languages; // most files first
    std::vector<std::string> skipped; // files too big to be read
    std::vector<std::string> partial; // files the parser did not fully understand
    std::vector<std::vector<std::string>> cycles; // of includes and imports
    std::string version; // saved before the map changed, empty: none
    bool isTruncated = false; // too many files: not all were read
};

struct Linked {
    std::filesystem::path folder;
    std::vector<std::string> languages;
    std::vector<std::string> packs; // enabled by this link
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

/* link */
std::filesystem::path linked_folder(const xdraft::model::Project& project); // throws InvalidAction: not linked
// Records the folder and enables the packs of its languages. Nothing is written in it
xdraft::scan::Linked link_project(xdraft::model::Workspace& workspace, const std::filesystem::path& target);
inline void forget_link(xdraft::model::Workspace& workspace) {workspace.setSetting("link.path", "");}; // the map stays
/* scan */
// Parses the linked project and replaces the map. Throws InvalidAction, Read, Write
xdraft::scan::Report scan_project(xdraft::model::Workspace& workspace, std::string_view author);
/* report */
std::string report_text(const xdraft::scan::Report& report);
xdraft::model::Value to_value(const xdraft::scan::Report& report);

} // namespace end

#endif /* SCANNER_H */
