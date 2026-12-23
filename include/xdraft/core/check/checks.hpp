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
##  @file checks.hpp

File Description:
##  Every check of a project, in one call
\**************************************************************/

#ifndef CHECKS_H
    #define CHECKS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Project, Value
    #include "../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include "CheckType.hpp"            // xdraft::check::Finding, Options
    #include <string_view>              // std::string_view
    #include <cstddef>                  // std::size_t
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::check { // namespace start

// Errors first, then by element
std::vector<xdraft::check::Finding> run_checks(const xdraft::model::Project& project, const xdraft::pack::PackSet& packs,
    const xdraft::check::Options& options = {});
std::size_t count_of(const std::vector<xdraft::check::Finding>& findings, std::string_view severity);
xdraft::model::Value to_value(const std::vector<xdraft::check::Finding>& findings);
// One line per finding, then the counts
std::string findings_text(const std::vector<xdraft::check::Finding>& findings);

} // namespace end

#endif /* CHECKS_H */
