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
##  @file ClangParser.hpp

File Description:
##  The C and C++ sources read through libclang, with the flags of compile_commands.json
\**************************************************************/

//@

#ifndef CLANGPARSER_H
    #define CLANGPARSER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "TreeSitterParser.hpp" // xdraft::scan::TreeSitterParser, IParser, ParsedFile
    #include <string_view>          // std::string_view
    #include <filesystem>           // std::filesystem::path
    #include <memory>               // std::unique_ptr
    #include <string>               // std::string
    #include <vector>               // std::vector
    #include <map>                  // std::map

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::scan { // namespace start

struct IndexDeleter {
    void operator()(void* index) const;
};

// What is kept of the compile commands: only the flags that say what is read, never what is loaded or run
struct CompileFlags {
    std::map<std::string, std::vector<std::string>> files; // <absolute file, flags>
    std::vector<std::string> shared; // include folders and defines of every command, for the files without one
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// `database` is the text of a compile_commands.json, a broken one gives no flag
xdraft::scan::CompileFlags compile_flags(std::string_view database);

    //----------------------------------------------------------------//
    /* CLASS */

/*
 * The includes, and every declaration of a file libclang can't open, come from tree-sitter
*/
class ClangParser final: public xdraft::scan::IParser {
    private:
        std::filesystem::path _root;
        xdraft::scan::CompileFlags _flags;
        xdraft::scan::TreeSitterParser _fallback;
        std::unique_ptr<void, xdraft::scan::IndexDeleter> _index;

    public:
        // ---------- Pre-Function -------- //
        // nullptr without a compile_commands.json in the folder or in its build folder
        _nodiscard static std::unique_ptr<xdraft::scan::ClangParser> open(const std::filesystem::path& root);
        _nodiscard bool handles(std::string_view extension) const override;
        _nodiscard xdraft::scan::ParsedFile parse(std::string_view path, std::string_view source) override;

        // ---------- Constructor --------- //
        ClangParser(const std::filesystem::path& root, xdraft::scan::CompileFlags flags);
};

} // namespace end

#endif /* CLANGPARSER_H */
