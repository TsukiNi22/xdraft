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
##  The source files of a linked project that a scan reads, and the ids their folders give
\**************************************************************/

//@

#ifndef FILES_H
    #define FILES_H

    //----------------------------------------------------------------//
    /* DEFINE */

    #define XDRAFT_SCAN_FILE_LIMIT 1048576 // bytes: a bigger source file is left out
    #define XDRAFT_SCAN_FILES_LIMIT 20000 // files of one scan

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <string_view>   // std::string_view
    #include <filesystem>    // std::filesystem::path
    #include <string>        // std::string
    #include <vector>        // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::scan { // namespace start

struct SourceFile {
    std::filesystem::path path;
    std::string relative; // from the linked folder, '/' between folders
    std::string language;
};

struct Collected {
    std::vector<xdraft::scan::SourceFile> files; // by relative path
    std::vector<std::string> skipped; // relative path, too big
    bool isTruncated = false; // XDRAFT_SCAN_FILES_LIMIT was reached
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Hidden folders, symbolic links, installed dependencies and build folders are never read. Throws Read
xdraft::scan::Collected collect_sources(const std::filesystem::path& root, const std::vector<std::string>& exclude);
std::vector<std::string> languages_of(const xdraft::scan::Collected& collected); // most files first
// Folder prefixes to remove from ids when project.toml gives none: "include/<name>" and "src/<name>"
std::vector<std::string> guess_strip(const xdraft::scan::Collected& collected);
// The module of a file: its folders without the longest prefix of `strip`, each a valid name
std::string module_of_file(std::string_view relative, const std::vector<std::string>& strip);
std::string to_name(std::string_view text); // the closest valid name of an id

} // namespace end

#endif /* FILES_H */
