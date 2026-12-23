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
##  @file TreeSitterParser.hpp

File Description:
##  The sources read through tree-sitter
\**************************************************************/

//@

#ifndef TREESITTERPARSER_H
    #define TREESITTERPARSER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include "IParser.hpp"       // xdraft::scan::IParser, ParsedFile
    #include <string_view>       // std::string_view
    #include <memory>            // std::unique_ptr

    //----------------------------------------------------------------//
    /* STRUCT */

struct TSParser; // of tree-sitter

namespace xdraft::scan { // namespace start

struct ParserDeleter {
    void operator()(TSParser* parser) const;
};

    //----------------------------------------------------------------//
    /* CLASS */

class TreeSitterParser final: public xdraft::scan::IParser {
    private:
        std::unique_ptr<TSParser, xdraft::scan::ParserDeleter> _parser;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool handles(std::string_view extension) const override;
        _nodiscard xdraft::scan::ParsedFile parse(std::string_view path, std::string_view source) override;

        // ---------- Constructor --------- //
        TreeSitterParser(void);
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Language of a file by its extension: c, cpp, python, rust, javascript, typescript; empty: not read
std::string_view language_of(std::string_view extension);

} // namespace end

#endif /* TREESITTERPARSER_H */
