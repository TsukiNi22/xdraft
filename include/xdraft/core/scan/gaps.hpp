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
##  @file gaps.hpp

File Description:
##  The gaps between the design and the map, and the operations that make the design follow the code
\**************************************************************/

//@

#ifndef GAPS_H
    #define GAPS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Project, Value
    #include "../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::scan { // namespace start

struct Gap {
    /* missing_in_code, not_in_design, kind_differs, member_missing, member_extra, member_differs, link_missing, link_extra */
    std::string code;
    std::string element; // id
    std::string subject; // member name or link target, empty: the element
    std::string message;
    bool operator==(const xdraft::scan::Gap&) const = default;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// "member_extra:core/Store:load": what `accept` takes
inline std::string id_of(const xdraft::scan::Gap& gap) {return gap.code + ":" + gap.element + (gap.subject.empty() ? "" : ":" + gap.subject);};
// Empty when there is no map: nothing was scanned
std::vector<xdraft::scan::Gap> gaps_of(const xdraft::model::Project& project, const xdraft::pack::PackSet& packs);
// Operations on the design for these gaps, by id. Throws UnknownId
xdraft::model::Value accept_operations(const xdraft::model::Project& project, const xdraft::pack::PackSet& packs,
    const std::vector<std::string>& ids);
std::string gaps_text(const std::vector<xdraft::scan::Gap>& gaps); // one line each
xdraft::model::Value to_value(const std::vector<xdraft::scan::Gap>& gaps);

} // namespace end

#endif /* GAPS_H */
