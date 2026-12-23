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
##  @file diff.hpp

File Description:
##  Differences between two states of a design, for people and for an AI
\**************************************************************/

#ifndef DIFF_H
    #define DIFF_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Elements, Value
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::model { // namespace start

struct Difference {
    std::string id;
    std::string change; // added, removed, changed
    std::vector<std::string> details; // one line each, empty for added and removed
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

std::vector<xdraft::model::Difference> differences(const xdraft::model::Elements& from, const xdraft::model::Elements& to);
std::vector<std::string> diff_lines(const std::vector<xdraft::model::Difference>& differences); // "+ id", "- id", "~ id: ..."
xdraft::model::Value to_value(const std::vector<xdraft::model::Difference>& differences);

} // namespace end

#endif /* DIFF_H */
