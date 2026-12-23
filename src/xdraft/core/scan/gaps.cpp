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
##  @file gaps.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/core/scan/gaps.hpp"
#include <algorithm>
#include <cctype>
#include <set>

// Kinds that can describe the same declaration of a code
static const std::vector<std::set<std::string_view>> SAME_KINDS = {
    {"function", "hook", "component"}, {"class", "struct", "type", "context"}, {"interface", "effect"}, {"enum", "type"},
};

static bool same_kind(std::string_view a, std::string_view b)
{
    return a == b || std::ranges::any_of(SAME_KINDS,
        [a, b](const std::set<std::string_view>& kinds) {return kinds.contains(a) && kinds.contains(b);});
}

// "const std::string &" and "string" say the same type in a design
static std::string plain_type(std::string_view written)
{
    std::string type(written);

    for (std::size_t at = type.find("const "); at != std::string::npos; at = type.find("const "))
        type.erase(at, 6);
    std::erase_if(type, [](const char c) {return c == ' ' || c == '&' || c == '*';});
    for (std::size_t at = type.find("::"); at != std::string::npos; at = type.find("::")) {
        std::size_t start = at;
        while (start > 0 && (std::isalnum(static_cast<unsigned char>(type.at(start - 1))) || type.at(start - 1) == '_'))
            --start;
        type.erase(start, at + 2 - start);
    }
    return type;
}

// An empty type of the design accepts any
static bool same_type(const std::string& design, const std::string& code)
{
    return design.empty() || code.empty() || plain_type(design) == plain_type(code);
}

// The members of one name: a field and a method are not the same thing
static const xdraft::model::Member* member_of(const xdraft::model::Element& element, const xdraft::model::Member& wanted)
{
    const xdraft::model::Member* found = nullptr;

    for (const xdraft::model::Member& member: element.members) {
        if (member.name != wanted.name || (member.kind == "method") != (wanted.kind == "method")) continue;
        if (member.params.size() == wanted.params.size()) return &member;
        if (found == nullptr) found = &member;
    }
    return found;
}

// What the code says otherwise, empty: nothing
static std::string difference_of(const xdraft::model::Member& design, const xdraft::model::Member& code)
{
    const auto shown = [](const std::string& type) {return type.empty() ? std::string("none") : type;}; // xstyle: ignore CPP-AUTO (a lambda has no type to write)

    if (!same_type(design.type, code.type))
        return "its type is " + shown(code.type) + " in the code, " + design.type + " in the design";
    if (design.params.size() != code.params.size() && !design.params.empty())
        return "it takes " + std::to_string(code.params.size()) + " parameter(s) in the code, "
            + std::to_string(design.params.size()) + " in the design";
    for (std::size_t i = 0; i < design.params.size() && i < code.params.size(); ++i)
        if (!same_type(design.params.at(i).type, code.params.at(i).type))
            return "parameter " + std::to_string(i + 1) + " is " + shown(code.params.at(i).type) + " in the code, "
                + design.params.at(i).type + " in the design";
    return "";
}

// Dependencies and calls satisfy each other: a scan does not tell them apart as a design does
static std::string family_of(const xdraft::pack::PackSet& packs, const std::string& kind)
{
    const std::string category = packs.category(kind);

    return category == "call" ? "dependency" : category;
}

static bool has_link(const xdraft::model::Element& element, const xdraft::model::Link& wanted,
    const xdraft::pack::PackSet& packs)
{
    const std::string family = family_of(packs, wanted.kind);

    return std::ranges::any_of(element.links, [&](const xdraft::model::Link& link) {
        return link.to == wanted.to && family_of(packs, link.kind) == family;
    });
}

static bool is_compared(const xdraft::model::Elements& elements, const std::string& id)
{
    const auto it = elements.find(id);

    return it != elements.end() && it->second.kind != xdraft::model::MODULE_KIND;
}

static void member_gaps(const xdraft::model::Element& design, const xdraft::model::Element& code,
    std::vector<xdraft::scan::Gap>& gaps)
{
    for (const xdraft::model::Member& member: design.members) {
        const xdraft::model::Member* found = member_of(code, member);
        if (found == nullptr) {
            gaps.push_back({"member_missing", design.id, member.name, "'" + member.name + "' is not in the code"});
            continue;
        }
        if (const std::string difference = difference_of(member, *found); !difference.empty())
            gaps.push_back({"member_differs", design.id, member.name, "'" + member.name + "': " + difference});
    }
    for (const xdraft::model::Member& member: code.members)
        if (member.visibility == "public" && member_of(design, member) == nullptr)
            gaps.push_back({"member_extra", design.id, member.name, "'" + member.name + "' of the code is not in the design"});
}

static void link_gaps(const xdraft::model::Project& project, const xdraft::model::Element& design,
    const xdraft::model::Element& code, const xdraft::pack::PackSet& packs, std::vector<xdraft::scan::Gap>& gaps)
{
    for (const xdraft::model::Link& link: design.links) {
        if (packs.category(link.kind) == "note" || !is_compared(project.design, link.to)) continue;
        if (project.map.contains(link.to) && !has_link(code, link, packs))
            gaps.push_back({"link_missing", design.id, link.to, "'" + link.kind + "' to " + link.to + " is not in the code"});
    }
    for (const xdraft::model::Link& link: code.links)
        if (is_compared(project.design, link.to) && !has_link(design, link, packs))
            gaps.push_back({"link_extra", design.id, link.to,
                "the code has '" + link.kind + "' to " + link.to + ", not the design"});
}

std::vector<xdraft::scan::Gap> xdraft::scan::gaps_of(const xdraft::model::Project& project,
    const xdraft::pack::PackSet& packs)
{
    std::vector<xdraft::scan::Gap> gaps;

    if (project.map.empty()) return gaps;
    for (const auto &[id, element]: project.design) {
        if (element.kind == xdraft::model::MODULE_KIND) continue;

        const auto it = project.map.find(id);
        if (it == project.map.end()) {
            gaps.push_back({"missing_in_code", id, "", "designed, not found in the code"});
            continue;
        }
        if (!same_kind(element.kind, it->second.kind))
            gaps.push_back({"kind_differs", id, "",
                "a " + it->second.kind + " in the code, a " + element.kind + " in the design"});
        member_gaps(element, it->second, gaps);
        link_gaps(project, element, it->second, packs, gaps);
    }
    // what a file keeps to itself is no part of a design
    for (const auto &[id, element]: project.map)
        if (element.kind != xdraft::model::MODULE_KIND && element.visibility != "private" && !project.design.contains(id))
            gaps.push_back({"not_in_design", id, "", "a " + element.kind + " of the code, not designed"});
    return gaps;
}

// The member as the code has it, with what only the design knows of it
static xdraft::model::Value member_put(const std::string& id, const xdraft::model::Member& code,
    const xdraft::model::Member* design)
{
    xdraft::model::Member member = code;

    if (design != nullptr) {
        member.summary = design->summary;
        member.exit = design->exit;
    }
    return {{"op", "member_put"}, {"id", id}, {"member", xdraft::model::to_value(member)}};
}

static xdraft::model::Value member_remove(const std::string& id, const xdraft::model::Member& member)
{
    xdraft::model::Value params = xdraft::model::Value::array();

    for (const xdraft::model::Param& param: member.params)
        params.push_back(param.type);
    return {{"op", "member_remove"}, {"id", id}, {"name", member.name}, {"params", std::move(params)}};
}

static void member_operations(const xdraft::scan::Gap& gap, const xdraft::model::Element& design,
    const xdraft::model::Element& code, xdraft::model::Value& ops)
{
    if (gap.code == "member_extra") {
        for (const xdraft::model::Member& member: code.members)
            if (member.name == gap.subject && member_of(design, member) == nullptr)
                ops.push_back(member_put(gap.element, member, nullptr));
        return;
    }
    for (const xdraft::model::Member& member: design.members) {
        if (member.name != gap.subject) continue;

        const xdraft::model::Member* found = member_of(code, member);
        if (gap.code == "member_missing" && found == nullptr) {
            ops.push_back(member_remove(gap.element, member));
        } else if (gap.code == "member_differs" && found != nullptr && !difference_of(member, *found).empty()) {
            ops.push_back(member_remove(gap.element, member));
            ops.push_back(member_put(gap.element, *found, &member));
        }
    }
}

static xdraft::model::Value add_operation(const xdraft::model::Element& code)
{
    xdraft::model::Value members = xdraft::model::Value::array();

    for (const xdraft::model::Member& member: code.members)
        members.push_back(xdraft::model::to_value(member));
    return {{"op", "add"}, {"id", code.id}, {"kind", code.kind}, {"visibility", code.visibility},
        {"fields", code.fields.is_object() ? code.fields : xdraft::model::Value::object()}, {"members", std::move(members)}};
}

xdraft::model::Value xdraft::scan::accept_operations(const xdraft::model::Project& project,
    const xdraft::pack::PackSet& packs, const std::vector<std::string>& ids)
{
    const std::vector<xdraft::scan::Gap> gaps = xdraft::scan::gaps_of(project, packs);
    xdraft::model::Value adds = xdraft::model::Value::array();
    xdraft::model::Value changes = xdraft::model::Value::array();
    xdraft::model::Value links = xdraft::model::Value::array();
    std::set<std::string> added;
    std::vector<const xdraft::scan::Gap*> wanted;

    for (const std::string& id: ids) {
        const auto it = std::ranges::find_if(gaps,
            [&id](const xdraft::scan::Gap& gap) {return xdraft::scan::id_of(gap) == id;});
        if (it == gaps.end())
            throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no such gap: " + id);
        wanted.push_back(&*it);
        if (it->code == "not_in_design") added.insert(it->element);
    }
    const auto exists = [&](const std::string& id) {return project.design.contains(id) || added.contains(id);}; // xstyle: ignore CPP-AUTO (a lambda has no type to write)

    for (const xdraft::scan::Gap* gap: wanted) {
        const std::string& id = gap->element;

        if (gap->code == "not_in_design") {
            const xdraft::model::Element& code = project.map.at(id);
            adds.push_back(add_operation(code));
            for (const xdraft::model::Link& link: code.links)
                if (exists(link.to)) links.push_back({{"op", "link"}, {"id", id}, {"kind", link.kind}, {"to", link.to}});
        } else if (gap->code == "missing_in_code") {
            changes.push_back({{"op", "remove"}, {"id", id}});
        } else if (gap->code == "kind_differs") {
            changes.push_back({{"op", "set"}, {"id", id}, {"kind", project.map.at(id).kind}});
        } else if (gap->code == "link_missing") {
            for (const xdraft::model::Link& link: project.design.at(id).links)
                if (link.to == gap->subject && !has_link(project.map.at(id), link, packs))
                    changes.push_back({{"op", "unlink"}, {"id", id}, {"kind", link.kind}, {"to", link.to}});
        } else if (gap->code == "link_extra") {
            for (const xdraft::model::Link& link: project.map.at(id).links)
                if (link.to == gap->subject && !has_link(project.design.at(id), link, packs))
                    links.push_back({{"op", "link"}, {"id", id}, {"kind", link.kind}, {"to", link.to}});
        } else {
            member_operations(*gap, project.design.at(id), project.map.at(id), changes);
        }
    }
    // the elements first: links and changes may need them
    for (const xdraft::model::Value& op: changes)
        adds.push_back(op);
    for (const xdraft::model::Value& op: links)
        adds.push_back(op);
    return adds;
}

std::string xdraft::scan::gaps_text(const std::vector<xdraft::scan::Gap>& gaps)
{
    std::string text;

    for (const xdraft::scan::Gap& gap: gaps)
        text += xdraft::scan::id_of(gap) + "  " + gap.message + "\n";
    return text + std::to_string(gaps.size()) + " gap(s)\n";
}

xdraft::model::Value xdraft::scan::to_value(const std::vector<xdraft::scan::Gap>& gaps)
{
    xdraft::model::Value value = xdraft::model::Value::array();

    for (const xdraft::scan::Gap& gap: gaps)
        value.push_back({{"id", xdraft::scan::id_of(gap)}, {"code", gap.code}, {"element", gap.element},
            {"subject", gap.subject}, {"message", gap.message}});
    return value;
}
