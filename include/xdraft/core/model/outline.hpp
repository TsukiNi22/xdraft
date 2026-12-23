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
##  @file outline.hpp

File Description:
##  Compact text views of a model, the same for the CLI and for the AIs
\**************************************************************/

#ifndef OUTLINE_H
    #define OUTLINE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Elements, Member, Changeset
    #include <string_view>     // std::string_view
    #include <cstddef>         // std::size_t
    #include <string>          // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::model { // namespace start

// Tree of the modules and elements under `module` (empty: all), `depth` levels of it (0: all)
std::string outline_text(const xdraft::model::Elements& elements, std::string_view module = "", const std::size_t depth = 0);
// One element with its members, its links and what uses it. Throws UnknownId
std::string element_text(const xdraft::model::Elements& elements, std::string_view id);
// The id, the summary, a tag or a member name holds `text` (any case)
bool matches_text(const xdraft::model::Element& element, std::string_view text);
// One line per element matches_text() keeps, of `kind` when given
std::string search_text(const xdraft::model::Elements& elements, std::string_view text, std::string_view kind = "");
std::string member_text(const xdraft::model::Member& member); // "+ load(folder: Path): bool"
// One line per element an edit touched: "+ id", "- id", "~ id"
std::string changes_text(const xdraft::model::Changeset& changes);

} // namespace end

#endif /* OUTLINE_H */
