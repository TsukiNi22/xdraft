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
##  @file files.hpp

File Description:
##  Writing generated files in a folder the user chose: never over a file, never out of the folder
\**************************************************************/

//@

#ifndef GENERATEFILES_H // xstyle: ignore CPP-GUARD-NAME (FILES_H is core/scan/files.hpp)
    #define GENERATEFILES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Project
    #include "GenerateType.hpp"         // xdraft::generate::GeneratedFile, Written
    #include <string_view>              // std::string_view
    #include <filesystem>               // std::filesystem::path
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::generate { // namespace start

bool inside_path(std::string_view path); // relative, '/' between folders, no "." or "..": stays in its folder
// The linked project is only read: throws InvalidAction for a folder of it
void check_output_folder(const xdraft::model::Project& project, const std::filesystem::path& folder);
// A file already there is kept as it is. Throws InvalidArgument (path), Write
xdraft::generate::Written write_new(const std::vector<xdraft::generate::GeneratedFile>& files,
    const std::filesystem::path& folder);

} // namespace end

#endif /* GENERATEFILES_H */
