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
##  @file actions.hpp

File Description:
##  The actions of the editors: same names and keys in the terminal, the window and the web page
\**************************************************************/

#ifndef ACTIONS_H
    #define ACTIONS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include <string_view>       // std::string_view
    #include <string>            // std::string
    #include <vector>            // std::vector

    //----------------------------------------------------------------//
    /* ENUM */

namespace xdraft::ui { // namespace start

enum class Front {
    Gui,
    Web,
    Tty,
};

    //----------------------------------------------------------------//
    /* STRUCT */

// Keys of several: "a; b". Terminal names are the ones of x::term, the others the ones of x::design
struct Action {
    std::string_view id;
    std::string_view keys; // of the window
    std::string_view web;
    std::string_view tty;
    std::string_view label;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// The actions of the editor alone: the ones every application shares are in x::design
_nodiscard const std::vector<xdraft::ui::Action>& own_actions(void);
// Keys of an action in the form of the front, shared or not. Empty: no such action or no key
_nodiscard std::vector<std::string> keys_of(std::string_view id, const xdraft::ui::Front front);
_nodiscard std::string label_of(std::string_view id);
// Every action a help lists, the shared ones the editor uses first
_nodiscard std::vector<std::string_view> action_ids(void);

} // namespace end

#endif /* ACTIONS_H */
