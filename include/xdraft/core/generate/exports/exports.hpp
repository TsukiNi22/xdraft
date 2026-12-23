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
##  @file exports.hpp

File Description:
##  Exports of a design or of a map: JSON, XML, Mermaid, DOT, SVG, pseudocode tree
\**************************************************************/

//@

#ifndef EXPORTS_H
    #define EXPORTS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include "ExportType.hpp"    // xdraft::exports::Format, FormatInfo, Subject
    #include <string_view>       // std::string_view
    #include <optional>          // std::optional
    #include <string>            // std::string
    #include <array>             // std::array

    //----------------------------------------------------------------//
    /* DEFINE */

    #define XDRAFT_FORMATS 7

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::exports { // namespace start

// The design of a project, or its map. The result refers to both arguments
_nodiscard xdraft::exports::Subject subject_of(const xdraft::model::Project& project, const xdraft::pack::PackSet& packs,
    const bool map);
const std::array<xdraft::exports::FormatInfo, XDRAFT_FORMATS>& formats(void);
std::optional<xdraft::exports::Format> format_of(std::string_view name);
// Every format but Png, drawn by the window library: throws InvalidArgument
std::string text_of(const xdraft::exports::Subject& subject, const xdraft::exports::Format format);

/* one per format */
std::string json_text(const xdraft::exports::Subject& subject);
std::string xml_text(const xdraft::exports::Subject& subject);
std::string mermaid_text(const xdraft::exports::Subject& subject);
std::string dot_text(const xdraft::exports::Subject& subject);
std::string svg_text(const xdraft::exports::Subject& subject); // light scheme of the suite
std::string tree_text(const xdraft::exports::Subject& subject);

} // namespace end

#endif /* EXPORTS_H */
