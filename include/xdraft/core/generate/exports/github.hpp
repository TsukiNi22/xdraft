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
##  @file github.hpp

File Description:
##  An export sent to a repository of GitHub, through the program `gh` of the user
\**************************************************************/

//@

#ifndef GITHUB_H
    #define GITHUB_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <x/app/process/Command.hpp>   // x::app::CommandResult
    #include <string_view>                 // std::string_view
    #include <functional>                  // std::function
    #include <optional>                    // std::optional
    #include <string>                      // std::string
    #include <vector>                      // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::exports { // namespace start

struct Destination {
    std::string repository; // owner/name
    std::string path; // of the file in the repository
    std::string branch; // empty: the default one
};

    //----------------------------------------------------------------//
    /* TYPEDEF */

// Runs `gh` with these arguments, replaced in the tests
using Gh = std::function<x::app::CommandResult(const std::vector<std::string>& args)>;

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// "owner/name:folder/file". Throws InvalidArgument
xdraft::exports::Destination destination_of(std::string_view text, std::string_view branch = "");
xdraft::exports::Gh default_gh(void);
// The version of the file already there, nullopt: none. Throws InvalidAction (gh)
std::optional<std::string> remote_version(const xdraft::exports::Destination& destination, const xdraft::exports::Gh& gh);
// One commit with the file. `replaces`: the version remote_version() gave, so nothing newer is lost.
// Throws InvalidAction (gh), Write
void upload(const xdraft::exports::Destination& destination, const std::string& content,
    const std::optional<std::string>& replaces, const xdraft::exports::Gh& gh);

} // namespace end

#endif /* GITHUB_H */
