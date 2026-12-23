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
##  @file declaration.hpp

File Description:
##  A member typed as it is shown: "+ load(path: Path): bool"
\**************************************************************/

#ifndef DECLARATION_H
    #define DECLARATION_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Member
    #include <string_view>     // std::string_view

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::model { // namespace start

/*
 * [+ - # ~ ] name [(name: type, ...)] [: type] [static] [abstract] [exit: condition] [- summary]
 * Parentheses make a method, else a field. Throws Parser
*/
xdraft::model::Member parse_member(std::string_view declaration);
// The operation that removes a member: by its name alone, or with its parameters when parentheses are written
xdraft::model::Value member_removal(std::string_view id, std::string_view declaration); // throws Parser

} // namespace end

#endif /* DECLARATION_H */
