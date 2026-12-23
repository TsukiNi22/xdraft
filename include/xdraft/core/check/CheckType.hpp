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
##  @file CheckType.hpp

File Description:
##  Types of the checks: findings and what to run
\**************************************************************/

#ifndef CHECKTYPE_H
    #define CHECKTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <filesystem>   // std::filesystem::path
    #include <string>       // std::string
    #include <vector>       // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::check { // namespace start

struct Finding {
    std::string severity = "error"; // error, warning, info
    std::string code; // of the check, ex: "module-cycle"
    std::string element; // id, empty: the project
    std::string message;
    std::vector<std::string> others; // other ids it is about
    bool operator==(const xdraft::check::Finding&) const = default;
};

struct Options {
    std::string view = "design"; // design, map
    std::filesystem::path trustFile; // of the script rules, empty: none is trusted
    bool scripts = false; // run the trusted script rules
};

} // namespace end

#endif /* CHECKTYPE_H */
