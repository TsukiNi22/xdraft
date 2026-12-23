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
##  @file structure.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/model/operations.hpp"
#include "xdraft/core/check/passes.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <set>

using Findings = std::vector<xdraft::check::Finding>;

static bool allows(const std::vector<std::string>& types, const std::string& type)
{
    return types.empty() || std::ranges::find(types, type) != types.end();
}

static void check_members(const xdraft::model::Element& element, const xdraft::pack::NodeType* type, Findings& findings)
{
    std::set<std::string> signatures;

    for (const xdraft::model::Member& member: element.members) {
        if (type != nullptr && std::ranges::find(type->members, member.kind) == type->members.end())
            findings.push_back({"error", "member-kind", element.id,
                "a " + element.kind + " has no member of kind '" + member.kind + "' (" + member.name + ")", {}});
        if (!signatures.insert(xdraft::model::signature_of(member)).second)
            findings.push_back({"error", "duplicate-member", element.id, "declared twice: " + xdraft::model::signature_of(member), {}});
    }
}

static void check_links(const xdraft::check::Context& context, const xdraft::model::Element& element, Findings& findings)
{
    std::set<std::pair<std::string, std::string>> seen;
    std::set<std::string> singles;

    for (const xdraft::model::Link& link: element.links) {
        const xdraft::pack::LinkType* type = context.packs().link(link.kind);
        const auto target = context.elements().find(link.to);
        if (target == context.elements().end()) {
            findings.push_back({"error", "missing-target", element.id, link.kind + " a missing element: " + link.to, {link.to}});
            continue;
        }
        if (!seen.insert({link.kind, link.to}).second)
            findings.push_back({"warning", "duplicate-link", element.id, "linked twice: " + link.kind + " " + link.to, {link.to}});
        if (type == nullptr) {
            findings.push_back({"error", "unknown-link", element.id, "no pack declares the link '" + link.kind + "'", {link.to}});
            continue;
        }
        if (!allows(type->from, element.kind) || !allows(type->to, target->second.kind))
            findings.push_back({"error", "link-ends", element.id,
                "a " + element.kind + " can't " + link.kind + " a " + target->second.kind + " (" + link.to + ")", {link.to}});
        if (type->isSingle && !singles.insert(link.kind).second)
            findings.push_back({"error", "single-link", element.id, "only one '" + link.kind + "' link is allowed", {link.to}});
    }
}

// A private element is for its module, an internal one for its top module, and the same for their modules
static bool is_visible(const xdraft::model::Elements& elements, const std::string& from, const std::string& to)
{
    for (std::string id = to; !id.empty(); id = xdraft::model::module_of(id)) {
        const auto it = elements.find(id);
        if (it == elements.end()) continue;
        const std::string owner = xdraft::model::module_of(id);
        if (it->second.visibility == "private" && !owner.empty() && !xdraft::model::is_under(from, owner)) return false;
        if (it->second.visibility == "internal" && !xdraft::model::top_module(id).empty()
            && !xdraft::model::is_under(from, xdraft::model::top_module(id))) return false;
    }
    return true;
}

static void check_visibility(const xdraft::check::Context& context, const xdraft::model::Element& element, Findings& findings)
{
    std::set<std::string> reported;

    for (const xdraft::check::Edge& edge: context.edges(element.id))
        if (!is_visible(context.elements(), element.id, edge.to) && reported.insert(edge.to).second)
            findings.push_back({"error", "visibility", element.id, "uses " + edge.to + " which is not visible from here", {edge.to}});
}

static void check_types(const xdraft::check::Context& context, const xdraft::model::Element& element, Findings& findings)
{
    std::set<std::string> unknown;

    for (const std::string& text: xdraft::check::types_of(element))
        for (const std::string& name: xdraft::check::type_names(text))
            if (!context.isKnownType(name) && unknown.insert(name).second)
                findings.push_back({"warning", "unknown-type", element.id,
                    "unknown type '" + name + "' (declare it, or list it in `externals`)", {}});
}

static void check_names(const xdraft::check::Context& context, Findings& findings)
{
    std::map<std::string, std::vector<std::string>> names;

    for (const auto &[id, element]: context.elements())
        if (element.kind != xdraft::model::MODULE_KIND) names[xdraft::model::name_of(id)].push_back(id);
    for (const auto &[name, ids]: names) {
        if (ids.size() < 2) continue;
        findings.push_back({"warning", "duplicate-name", ids.front(),
            "'" + name + "' names " + std::to_string(ids.size()) + " elements", {ids.begin() + 1, ids.end()}});
    }
}

static void check_orphans(const xdraft::check::Context& context, Findings& findings)
{
    std::set<std::string> used;
    std::size_t count = 0;

    for (const auto &[id, element]: context.elements()) {
        for (const xdraft::check::Edge& edge: context.edges(id)) {
            used.insert(id);
            used.insert(edge.to);
        }
        if (element.kind != xdraft::model::MODULE_KIND) ++count;
    }
    if (count < 2) return;
    for (const auto &[id, element]: context.elements())
        if (element.kind != xdraft::model::MODULE_KIND && !used.contains(id))
            findings.push_back({"info", "orphan", id, "linked to nothing", {}});
}

void xdraft::check::check_structure(const xdraft::check::Context& context, Findings& findings)
{
    for (const std::string& problem: context.packs().problems())
        findings.push_back({"error", "pack", "", problem, {}});
    for (const auto &[id, element]: context.elements()) {
        const xdraft::pack::NodeType* type = context.packs().type(element.kind);
        if (type == nullptr)
            findings.push_back({"error", "unknown-kind", id, "no pack declares the node type '" + element.kind + "'", {}});
        check_members(element, type, findings);
        check_links(context, element, findings);
        check_visibility(context, element, findings);
        check_types(context, element, findings);
    }
    check_names(context, findings);
    check_orphans(context, findings);
}
