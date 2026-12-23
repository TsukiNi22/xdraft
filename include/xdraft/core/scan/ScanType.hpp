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
##  @file ScanType.hpp

File Description:
##  What a parser reads in one source file
\**************************************************************/

//@

#ifndef SCANTYPE_H
    #define SCANTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Member
    #include <cstdint>                  // std::uint32_t
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::scan { // namespace start

// A name used by a declaration, resolved once every file is read
struct Reference {
    std::string name; // as written, may be qualified
    std::string how; // inherits, implements, composes, aggregates, uses, calls
};

struct Declaration {
    std::string name;
    std::string scope; // namespaces and outer types, joined by "::"
    std::string kind; // class, struct, interface, enum, function, type, component, hook
    std::string returns; // of a function
    std::vector<xdraft::model::Member> members;
    std::vector<xdraft::scan::Reference> references;
    std::uint32_t line = 0;
    bool isExact = true; // false: read in a part of the file that did not parse
    bool isLocal = false; // not seen outside of its file
};

// What is written apart from a declaration: a method defined outside of its class, an `impl` block
struct Addition {
    std::string owner; // name of the declaration
    std::vector<xdraft::model::Member> members;
    std::vector<xdraft::scan::Reference> references;
};

struct ParsedFile {
    std::string path; // from the linked folder, with '/'
    std::string language; // c, cpp, python, rust, javascript, typescript
    std::vector<xdraft::scan::Declaration> declarations;
    std::vector<xdraft::scan::Addition> additions;
    std::vector<std::string> includes; // as written
    bool isComplete = true; // false: some of it did not parse
};

} // namespace end

#endif /* SCANTYPE_H */
