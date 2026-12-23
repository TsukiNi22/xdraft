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
##  @file exports.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/generate/exports/exports.hpp"
#include <algorithm>

const std::array<xdraft::exports::FormatInfo, XDRAFT_FORMATS>& xdraft::exports::formats(void)
{
    static constexpr std::array<xdraft::exports::FormatInfo, XDRAFT_FORMATS> FORMATS = {{
        {xdraft::exports::Format::Json, "json", "json"},
        {xdraft::exports::Format::Xml, "xml", "xml"},
        {xdraft::exports::Format::Mermaid, "mermaid", "mmd"},
        {xdraft::exports::Format::Dot, "dot", "dot"},
        {xdraft::exports::Format::Svg, "svg", "svg"},
        {xdraft::exports::Format::Tree, "tree", "txt"},
        {xdraft::exports::Format::Png, "png", "png"},
    }};

    return FORMATS;
}

std::optional<xdraft::exports::Format> xdraft::exports::format_of(std::string_view name)
{
    const std::array<xdraft::exports::FormatInfo, XDRAFT_FORMATS>& all = xdraft::exports::formats();
    const auto it = std::ranges::find(all, name, &xdraft::exports::FormatInfo::name);

    if (it == all.end()) return std::nullopt;
    return it->format;
}

xdraft::exports::Subject xdraft::exports::subject_of(const xdraft::model::Project& project, const xdraft::pack::PackSet& packs,
    const bool map)
{
    static const xdraft::model::Positions NONE; // no box was ever moved
    const auto it = project.layout.find(map ? "map" : "design");

    return {
        .project = project.config.name,
        .elements = map ? project.map : project.design,
        .positions = it != project.layout.end() ? it->second : NONE,
        .packs = packs,
    };
}

std::string xdraft::exports::text_of(const xdraft::exports::Subject& subject, const xdraft::exports::Format format)
{
    switch (format) {
        case xdraft::exports::Format::Json:    return xdraft::exports::json_text(subject);
        case xdraft::exports::Format::Xml:     return xdraft::exports::xml_text(subject);
        case xdraft::exports::Format::Mermaid: return xdraft::exports::mermaid_text(subject);
        case xdraft::exports::Format::Dot:     return xdraft::exports::dot_text(subject);
        case xdraft::exports::Format::Svg:     return xdraft::exports::svg_text(subject);
        case xdraft::exports::Format::Tree:    return xdraft::exports::tree_text(subject);
        case xdraft::exports::Format::Png:     break;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a picture is not a text");
}
