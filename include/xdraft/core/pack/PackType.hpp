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
##  @file PackType.hpp

File Description:
##  Types of a node pack: node types, link types, skeleton templates
\**************************************************************/

#ifndef PACKTYPE_H
    #define PACKTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Rule
    #include <filesystem>               // std::filesystem::path
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::pack { // namespace start

struct FieldDef {
    std::string name;
    std::string type = "string"; // bool, string, int
    std::string title;
};

struct NodeType {
    std::string name;
    std::string title;
    std::string tone = "muted"; // accent, info, ok, warn, muted, normal: a role of the theme, never a color
    std::vector<std::string> members; // member kinds it accepts
    std::vector<xdraft::pack::FieldDef> fields;
    bool isInterface = false; // its methods must exist in what implements it
    bool isModule = false; // holds other elements
};

struct LinkType {
    std::string name;
    std::string title;
    std::vector<std::string> from; // node types, empty: any
    std::vector<std::string> to; // node types, empty: any
    std::string category = "dependency"; // dependency, inheritance, implementation, call, note
    std::string line = "solid"; // solid, dashed
    std::string head = "arrow"; // arrow, triangle, diamond, none
    bool isSingle = false; // one such link per source
};

struct Template {
    std::string type; // node type
    std::string path; // of the file to write, with tags
    std::string content;
};

struct Pack {
    std::string name;
    std::string title;
    std::string version = "1";
    std::vector<std::string> needs; // packs it is built on: the key `requires` of the file
    std::vector<std::string> builtins; // type names of the language, "std::*" for a whole scope
    std::vector<xdraft::pack::NodeType> types;
    std::vector<xdraft::pack::LinkType> links;
    std::vector<xdraft::pack::Template> templates;
    std::vector<xdraft::model::Rule> rules;
    std::filesystem::path file;
};

} // namespace end

#endif /* PACKTYPE_H */
