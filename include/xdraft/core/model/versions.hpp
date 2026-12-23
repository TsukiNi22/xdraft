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
##  @file versions.hpp

File Description:
##  Saved states of a project: save, list, load
\**************************************************************/

#ifndef VERSIONS_H
    #define VERSIONS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Project, Elements
    #include <string_view>     // std::string_view
    #include <filesystem>      // std::filesystem::path
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::model { // namespace start

struct Version {
    std::string id;
    std::string label;
    std::string created; // local time
    std::string author;
    xdraft::model::Elements design; // empty in a list
    xdraft::model::Elements map; // empty in a list
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Returns the id of the new version
std::string save_version(const xdraft::model::Project& project, std::string_view label, std::string_view author);
std::vector<xdraft::model::Version> list_versions(const std::filesystem::path& folder); // oldest first, without elements
// "current": the files as they are. Throws UnknownId, Parser
xdraft::model::Version load_version(const xdraft::model::Project& project, std::string_view id);

} // namespace end

#endif /* VERSIONS_H */
