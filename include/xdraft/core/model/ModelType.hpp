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
##  @file ModelType.hpp

File Description:
##  Types of the model: elements, members, links, project configuration
\**************************************************************/

#ifndef MODELTYPE_H
    #define MODELTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <x/app/settings/access.hpp>   // x::app::Value
    #include <filesystem>                  // std::filesystem::path
    #include <optional>                    // std::optional
    #include <cstdint>                     // std::uint32_t, std::int64_t
    #include <string>                      // std::string
    #include <vector>                      // std::vector
    #include <map>                         // std::map

    //----------------------------------------------------------------//
    /* TYPEDEF */

namespace xdraft::model { // namespace start

using Value = x::app::Value;

    //----------------------------------------------------------------//
    /* STRUCT */

struct Param {
    std::string name;
    std::string type;
    bool operator==(const xdraft::model::Param&) const = default;
};

struct Member {
    std::string name;
    std::string kind = "field"; // a member kind of the node type
    std::string type; // of a field, return type of a method
    std::string visibility = "public";
    std::string summary;
    std::string exit; // exit condition of a recursive function
    std::vector<xdraft::model::Param> params;
    bool isAbstract = false; // declared without a body
    bool isStatic = false;
    bool operator==(const xdraft::model::Member&) const = default;
};

struct Link {
    std::string kind; // a link type of a pack
    std::string to; // id of the target
    std::string label;
    bool operator==(const xdraft::model::Link&) const = default;
};

struct Source {
    std::string file; // empty: not found by a scan
    std::uint32_t line = 0;
    std::string confidence; // exact, likely
    bool operator==(const xdraft::model::Source&) const = default;
};

struct Element {
    std::string id; // path under design/ without .toml
    std::string kind; // node type of a pack
    std::string summary;
    std::string visibility = "public"; // public, internal, private
    std::vector<std::string> tags;
    xdraft::model::Value fields = xdraft::model::Value::object(); // of the node type
    std::vector<xdraft::model::Member> members;
    std::vector<xdraft::model::Link> links;
    xdraft::model::Source source; // map elements only
    bool operator==(const xdraft::model::Element&) const = default;
};

using Elements = std::map<std::string, xdraft::model::Element, std::less<>>;

struct Position {
    double x = 0;
    double y = 0;
    bool operator==(const xdraft::model::Position&) const = default;
};

using Positions = std::map<std::string, xdraft::model::Position, std::less<>>;

struct Layer {
    std::string name;
    std::vector<std::string> modules; // globs on ids
    std::vector<std::string> denied; // layers it must not depend on
};

struct Rule {
    std::string id;
    std::string kind; // forbid, require, max, name, field, script
    std::string from;
    std::string to;
    std::string link;
    std::string type;
    std::string field;
    std::string pattern;
    std::string script; // path in the project folder
    std::string severity = "error"; // error, warning, info
    std::string message;
    std::int64_t limit = 0;
};

enum class McpLevel {
    None,
    Read,
    Propose,
    Write,
};

struct Config {
    std::string name;
    std::vector<std::string> packs;
    std::vector<std::string> externals; // type names declared outside of the model
    xdraft::model::McpLevel level = xdraft::model::McpLevel::Propose;
    std::string linkPath; // scanned project, empty: none
    std::vector<std::string> exclude;
    std::vector<std::string> strip; // folder prefixes removed from the ids of the map
    std::vector<xdraft::model::Layer> layers;
    std::vector<xdraft::model::Rule> rules;
};

struct Project {
    std::filesystem::path folder; // the .xdraft folder
    xdraft::model::Config config;
    xdraft::model::Elements design;
    xdraft::model::Elements map;
    std::map<std::string, xdraft::model::Positions, std::less<>> layout; // "design", "map"
    std::vector<std::vector<std::string>> cycles; // includes of the last scan, each a path of files
};

// Old and new state of every element an edit touched, nullopt: it did not exist
struct Change {
    std::optional<xdraft::model::Element> before;
    std::optional<xdraft::model::Element> after;
};

using Changeset = std::map<std::string, xdraft::model::Change, std::less<>>;

} // namespace end

#endif /* MODELTYPE_H */
