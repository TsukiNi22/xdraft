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
##  @file ids.hpp

File Description:
##  Names and ids of the elements, globs on ids
\**************************************************************/

#ifndef IDS_H
    #define IDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <string_view>   // std::string_view
    #include <string>        // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::model { // namespace start

inline constexpr std::string_view MODULE_KIND = "module";

bool valid_name(std::string_view name); // one segment of an id
bool valid_id(std::string_view id);
void check_id(std::string_view id); // throws InvalidArgument
std::string module_of(std::string_view id); // "" at the root
std::string name_of(std::string_view id);
std::string top_module(std::string_view id); // first segment, "" for an element of the root
bool is_under(std::string_view id, std::string_view module); // itself included
bool glob_match(std::string_view glob, std::string_view id); // '*' stays in a segment, '**' crosses them
bool id_before(std::string_view a, std::string_view b); // order of the tree: segment by segment

} // namespace end

#endif /* IDS_H */
