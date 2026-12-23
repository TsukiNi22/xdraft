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
##  @file syntax.hpp

File Description:
##  The nodes of a parsed source, shorter to read than the C API
\**************************************************************/

//@

#ifndef SYNTAX_H
    #define SYNTAX_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include <tree_sitter/api.h> // TSNode
    #include <string_view>       // std::string_view
    #include <cstdint>           // std::uint32_t
    #include <string>            // std::string
    #include <vector>            // std::vector

    //----------------------------------------------------------------//
    /* DEFINE */

    // Nodes deeper than this are not read: a source may be written to exhaust the stack
    #define XDRAFT_SYNTAX_DEPTH 128

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::scan { // namespace start

/*
 * A node and the text it points in. A missing node is empty, and every call on it gives an empty result
*/
class Node {
    private:
        TSNode _node{};
        std::string_view _source;

    public:
        // ---------- Pre-Function -------- //
        /* getter */
        _nodiscard std::string_view type(void) const;
        _nodiscard std::string_view text(void) const;
        /* children */
        _nodiscard std::vector<xdraft::scan::Node> children(void) const; // the named ones
        _nodiscard xdraft::scan::Node field(std::string_view name) const;
        _nodiscard std::vector<xdraft::scan::Node> fields(std::string_view name) const; // each child of a repeated field
        _nodiscard xdraft::scan::Node first(std::string_view type) const; // first child of a type
        _nodiscard bool has(std::string_view token) const; // a child, keyword included
        // Every node of a type below this one, in source order
        _nodiscard std::vector<xdraft::scan::Node> all(std::string_view type) const;

        // ------------ Function ---------- //
        _nodiscard inline bool empty(void) const               {return ts_node_is_null(this->_node);};
        _nodiscard inline bool hasError(void) const            {return !this->empty() && ts_node_has_error(this->_node);};
        _nodiscard inline bool is(std::string_view type) const {return !this->empty() && this->type() == type;};
        _nodiscard inline std::uint32_t line(void) const       {return this->empty() ? 0 : ts_node_start_point(this->_node).row + 1;}; // from 1

        // ---------- Constructor --------- //
        Node(void) = default;
        Node(const TSNode node, std::string_view source): _node{node}, _source{source} { /* Nothing */ };
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

std::string squeezed(std::string_view text); // blanks and new lines as one space
std::string unquoted(std::string_view text); // without its quotes or angle brackets

} // namespace end

#endif /* SYNTAX_H */
