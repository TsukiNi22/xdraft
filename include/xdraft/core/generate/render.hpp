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
##  @file render.hpp

File Description:
##  Templates of the packs: {{tags}}, blocks and inverted blocks, rendered from a tree of values
\**************************************************************/

//@

#ifndef RENDER_H
    #define RENDER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Value
    #include <string_view>              // std::string_view
    #include <cstddef>                  // std::size_t
    #include <string>                   // std::string

    //----------------------------------------------------------------//
    /* DEFINE */

    #define XDRAFT_RENDER_LIMIT 4194304 // bytes of one rendered text

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::generate { // namespace start

// `where` names the template in the errors. A line that holds only a block tag is not written.
// Throws Parser (blocks that don't close) and OutOfBounds (a template that writes or repeats too much)
std::string render(std::string_view text, const xdraft::model::Value& context, std::string_view where);

} // namespace end

#endif /* RENDER_H */
