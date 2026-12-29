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
##  @file IParser.hpp

File Description:
##  A reader of source files
\**************************************************************/

//@

#ifndef SCAN_IPARSER_H
    #define SCAN_IPARSER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include "ScanType.hpp"      // xdraft::scan::ParsedFile
    #include <string_view>       // std::string_view

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::scan { // namespace start

/*
 * A source is untrusted: it is read, never run, never preprocessed by a command of the project
*/
class IParser {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual bool handles(std::string_view extension) const = 0; // with the dot
        _nodiscard virtual xdraft::scan::ParsedFile parse(std::string_view path, std::string_view source) = 0;

        // ----------- Destructor --------- //
        virtual ~IParser(void) = default;
};

} // namespace end

#endif /* SCAN_IPARSER_H */
