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
##  @file App.hpp

File Description:
##  The application: a command of the line, or one of the editors
\**************************************************************/

#ifndef APP_H
    #define APP_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>          // _cold, _nodiscard
    #include "ui/cli/Arguments.hpp"     // xdraft::cli::Arguments
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft { // namespace start

class App {
    private:
        xdraft::cli::Arguments _arguments;
        int _code = 0;

        // ---------- Pre-Function -------- //
        _nodiscard bool wantsEditor_(void) const;
        void openEditor_(void);

    public:
        // ---------- Pre-Function -------- //
        void run(void);

        // ------------ Function ---------- //
        /* setup */
        _cold inline void init(int argc, const char* const argv[]) {this->_arguments = xdraft::cli::parse_arguments(std::vector<std::string>(argv, argv + argc));};
        /* getter */
        _nodiscard inline int exit(void) const {return this->_code;};
};

} // namespace end

#endif /* APP_H */
