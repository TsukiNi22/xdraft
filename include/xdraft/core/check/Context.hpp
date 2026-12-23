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
##  @file Context.hpp

File Description:
##  What every check reads: the elements, their dependencies and the names of the types
\**************************************************************/

#ifndef CONTEXT_H
    #define CONTEXT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../model/ModelType.hpp"   // xdraft::model::Elements, Config, Element
    #include "../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include <string_view>              // std::string_view
    #include <string>                   // std::string
    #include <vector>                   // std::vector
    #include <map>                      // std::map

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::check { // namespace start

struct Edge {
    std::string to; // id of an existing element
    std::string kind; // link kind, "type": named by a member
    std::string category; // of the link
};

    //----------------------------------------------------------------//
    /* CLASS */

class Context {
    private:
        const xdraft::model::Elements& _elements;
        const xdraft::model::Config& _config;
        const xdraft::pack::PackSet& _packs;
        std::map<std::string, std::vector<std::string>, std::less<>> _names; // name -> ids, modules excluded
        std::map<std::string, std::vector<xdraft::check::Edge>, std::less<>> _edges; // source -> edges

        // ---------- Pre-Function -------- //
        /* building */
        void indexEdges_(const xdraft::model::Element& element);

    public:
        // ---------- Pre-Function -------- //
        /* types */
        _nodiscard std::string resolve(std::string_view name, std::string_view module) const; // id, empty: no element
        _nodiscard bool isKnownType(std::string_view name) const; // element, builtin, external or generic letter
        /* getter */
        _nodiscard const std::vector<xdraft::check::Edge>& edges(std::string_view id) const;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const xdraft::model::Elements& elements(void) const {return this->_elements;};
        _nodiscard inline const xdraft::model::Config& config(void) const     {return this->_config;};
        _nodiscard inline const xdraft::pack::PackSet& packs(void) const      {return this->_packs;};

        // ---------- Constructor --------- //
        // The elements, the configuration and the packs must live as long as the context
        Context(const xdraft::model::Elements& elements, const xdraft::model::Config& config, const xdraft::pack::PackSet& packs);
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Names a type text refers to: "map<std::string, Shape*>" -> map, std::string, Shape
std::vector<std::string> type_names(std::string_view text);
std::vector<std::string> types_of(const xdraft::model::Element& element); // every type text of an element

} // namespace end

#endif /* CONTEXT_H */
