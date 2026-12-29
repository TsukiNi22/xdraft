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
##  @file tags.hpp

File Description:
##  The values a template reads about one element: its names, its members and what it is linked to
\**************************************************************/

//@

#ifndef TAGS_H
    #define TAGS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Elements, Element, Value
    #include "../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include <string_view>              // std::string_view
    #include <string>                   // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::generate { // namespace start

// The tags of docs/dev/FORMAT.md "Templates"
xdraft::model::Value tags_of(const xdraft::model::Elements& elements, const xdraft::model::Element& element,
    const xdraft::pack::PackSet& packs, std::string_view project);
std::string snake_case(std::string_view name); // "HttpServer" -> "http_server"
std::string one_line(std::string text); // line ends -> spaces: a summary goes in a comment of one line

} // namespace end

#endif /* TAGS_H */
