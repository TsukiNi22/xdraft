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
##  @file passes.hpp

File Description:
##  The passes of the checks: each one adds its findings
\**************************************************************/

#ifndef PASSES_H
    #define PASSES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "CheckType.hpp"   // xdraft::check::Finding, Options
    #include "Context.hpp"     // xdraft::check::Context
    #include <filesystem>      // std::filesystem::path
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::check { // namespace start

// Kinds, links, members, duplicates, orphans, visibility, unknown types
void check_structure(const xdraft::check::Context& context, std::vector<xdraft::check::Finding>& findings);
// Cycles, recursion, inheritance, methods of interfaces
void check_semantics(const xdraft::check::Context& context, std::vector<xdraft::check::Finding>& findings);
// Layers and custom rules of the project and of the packs, but the script ones
void check_rules(const xdraft::check::Context& context, std::vector<xdraft::check::Finding>& findings);
// Script rules of the project
void check_scripts(const xdraft::check::Context& context, const std::filesystem::path& project,
    const xdraft::check::Options& options, std::vector<xdraft::check::Finding>& findings);

} // namespace end

#endif /* PASSES_H */
