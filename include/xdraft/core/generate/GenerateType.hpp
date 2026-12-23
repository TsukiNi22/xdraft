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
##  @file GenerateType.hpp

File Description:
##  Files made from a design, before they are written
\**************************************************************/

//@

#ifndef GENERATETYPE_H
    #define GENERATETYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <string>   // std::string
    #include <vector>   // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::generate { // namespace start

struct GeneratedFile {
    std::string path; // relative to the output folder, '/' between folders
    std::string content;
};

struct Skeleton {
    std::vector<xdraft::generate::GeneratedFile> files;
    std::vector<std::string> notes; // elements left out, with why
};

struct SkeletonOptions {
    std::string module; // only this module or element, empty: the whole design
    std::string pack; // templates of this pack, empty: the last pack that has some
};

struct Written {
    std::vector<std::string> written; // relative paths
    std::vector<std::string> kept; // a file was already there: left as it is
    std::vector<std::string> refused; // a link or a file in the way of the folders
};

} // namespace end

#endif /* GENERATETYPE_H */
