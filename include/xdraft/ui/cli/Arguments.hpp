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
##  @file Arguments.hpp

File Description:
##  The command line: the command, its words and its flags
\**************************************************************/

#ifndef ARGUMENTS_H
    #define ARGUMENTS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <x/app/cli/common.hpp>   // x::app::Common
    #include <cstddef>                // std::size_t
    #include <cstdint>                // std::uint16_t
    #include <string>                 // std::string
    #include <vector>                 // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::cli { // namespace start

struct Arguments {
    std::string command; // empty: the interface
    std::vector<std::string> targets; // the words after the command
    std::string project; // the .xdraft folder, empty: searched from the current folder
    std::string name;
    std::string packs; // separated by ','
    std::string kind;
    std::string summary;
    std::string label;
    std::string module; // of a skeleton
    std::string pack; // of the templates
    std::string github; // owner/repository:path
    std::string branch;
    std::size_t depth = 0; // 0 = every level
    std::size_t count = 20;
    std::uint16_t port = 0; // 0 = any free one
    bool map = false; // the map instead of the design
    bool yes = false;
    bool force = false;
    bool scripts = false;
    bool forget = false;
    bool deletion = false; // of a member
    bool http = false;
    bool dryRun = false;
    bool lan = false; // the web editor open to the local network
    bool confirm = true; // a device not accepted yet also needs a local yes (web --lan)
    x::app::Common common;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// `argv`: the program first. Throws the errors of the parser, NoneException (Exit) after the help
xdraft::cli::Arguments parse_arguments(const std::vector<std::string>& argv);
// Completion script of a shell, throws InvalidArgument for an unknown one
std::string completion_text(const std::string& shell, const std::vector<std::string>& commands);

} // namespace end

#endif /* ARGUMENTS_H */
