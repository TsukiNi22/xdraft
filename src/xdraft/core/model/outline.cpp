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
##  @file outline.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/model/ids.hpp"
#include <x/app/text.hpp>
#include <algorithm>
#include <set>

static std::string summary_of(const xdraft::model::Element& element)
{
    return element.summary.empty() ? "" : " - " + element.summary;
}

std::string xdraft::model::member_text(const xdraft::model::Member& member)
{
    const std::string_view mark = member.visibility == "private" ? "-" : member.visibility == "protected" ? "#"
        : member.visibility == "internal" ? "~" : "+";
    std::string text = std::string(mark) + " " + member.name;

    if (member.kind == "method" || !member.params.empty()) {
        std::string params;
        for (const xdraft::model::Param& param: member.params)
            params += (params.empty() ? "" : ", ") + (param.type.empty() ? param.name : param.name + ": " + param.type);
        text += "(" + params + ")";
    }
    if (!member.type.empty()) text += ": " + member.type;
    if (member.kind != "field" && member.kind != "method") text += " [" + member.kind + "]";
    if (member.isStatic) text += " static";
    if (member.isAbstract) text += " abstract";
    if (!member.exit.empty()) text += " exit: " + member.exit;
    if (!member.summary.empty()) text += " - " + member.summary;
    return text;
}

std::string xdraft::model::outline_text(const xdraft::model::Elements& elements, std::string_view module, const std::size_t depth)
{
    std::set<std::string> ids; // elements and the modules that hold them, in tree order
    std::string text;

    for (const auto &[id, _]: elements) {
        if (!module.empty() && !xdraft::model::is_under(id, module)) continue;
        for (std::string part = id; !part.empty() && part != module; part = xdraft::model::module_of(part))
            ids.insert(part);
    }

    std::vector<std::string> sorted(ids.begin(), ids.end());
    std::ranges::sort(sorted, xdraft::model::id_before);

    for (const std::string& id: sorted) {
        const std::string_view relative = std::string_view(id).substr(module.empty() ? 0 : module.size() + 1);
        const std::size_t level = static_cast<std::size_t>(std::ranges::count(relative, '/'));
        if (depth != 0 && level >= depth) continue;
        const auto it = elements.find(id);
        const std::string indent(level * 2, ' ');
        if (it == elements.end()) text += indent + xdraft::model::name_of(id) + "/\n";
        else if (it->second.kind == xdraft::model::MODULE_KIND)
            text += indent + xdraft::model::name_of(id) + "/" + summary_of(it->second) + "\n";
        else text += indent + xdraft::model::name_of(id) + ": " + it->second.kind + summary_of(it->second) + "\n";
    }
    return text;
}

std::string xdraft::model::element_text(const xdraft::model::Elements& elements, std::string_view id)
{
    const auto it = elements.find(id);
    std::string used;
    std::string text;

    if (it == elements.end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no element: " + std::string(id));

    const xdraft::model::Element& element = it->second;
    text = element.id + ": " + element.kind + " (" + element.visibility + ")" + summary_of(element) + "\n";
    if (!element.tags.empty()) {
        std::string tags;
        for (const std::string& tag: element.tags)
            tags += (tags.empty() ? "" : ", ") + tag;
        text += "tags: " + tags + "\n";
    }
    if (element.fields.is_object() && !element.fields.empty()) {
        std::string fields;
        for (const auto &[key, value]: element.fields.items())
            fields += (fields.empty() ? "" : ", ") + key + "=" + (value.is_string() ? value.get<std::string>() : value.dump());
        text += "fields: " + fields + "\n";
    }
    if (!element.members.empty()) {
        text += "members:\n";
        for (const xdraft::model::Member& member: element.members)
            text += "  " + xdraft::model::member_text(member) + "\n";
    }
    if (!element.links.empty()) {
        text += "links:\n";
        for (const xdraft::model::Link& link: element.links)
            text += "  " + link.kind + " -> " + link.to + (link.label.empty() ? "" : " (" + link.label + ")") + "\n";
    }
    for (const auto &[from, other]: elements)
        for (const xdraft::model::Link& link: other.links)
            if (link.to == element.id) used += "  " + link.kind + " <- " + from + "\n";
    if (!used.empty()) text += "used by:\n" + used;
    if (!element.source.file.empty())
        text += "source: " + element.source.file + ":" + std::to_string(element.source.line)
            + (element.source.confidence.empty() ? "" : " (" + element.source.confidence + ")") + "\n";
    return text;
}

bool xdraft::model::matches_text(const xdraft::model::Element& element, std::string_view text)
{
    const std::string needle = x::app::lower(text);
    const auto holds = [&needle](const std::string& value) {return x::app::lower(value).find(needle) != std::string::npos;};

    return holds(element.id) || holds(element.summary) || std::ranges::any_of(element.tags, holds)
        || std::ranges::any_of(element.members, [&holds](const xdraft::model::Member& member) {return holds(member.name);});
}

std::string xdraft::model::search_text(const xdraft::model::Elements& elements, std::string_view text, std::string_view kind)
{
    std::string result;

    for (const auto &[id, element]: elements) {
        if (!kind.empty() && element.kind != kind) continue;
        if (!xdraft::model::matches_text(element, text)) continue;
        result += id + ": " + element.kind + summary_of(element) + "\n";
    }
    return result;
}

std::string xdraft::model::changes_text(const xdraft::model::Changeset& changes)
{
    std::string text;

    for (const auto &[id, change]: changes)
        text += std::string(!change.before ? "+ " : !change.after ? "- " : "~ ") + id + "\n";
    return text;
}
