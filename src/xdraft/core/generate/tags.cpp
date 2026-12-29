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
##  @file tags.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/tags.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <cctype>
#include <array>
#include <set>

static constexpr std::array<std::string_view, 4> VISIBILITIES = {"public", "protected", "private", "internal"};

static std::string replaced(std::string text, const char from, std::string_view to)
{
    std::string result;

    for (const char c: text)
        if (c == from) result += to;
        else result += c;
    return result;
}

static std::string upper_case(std::string text)
{
    for (char& c: text)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return text;
}

std::string xdraft::generate::one_line(std::string text)
{
    std::erase(text, '\r');
    std::ranges::replace(text, '\n', ' ');
    return text;
}

// {{#sep}} is set on every item but the last, has_<name> once when there is one
static void add_list(xdraft::model::Value& tags, const std::string& name, std::vector<xdraft::model::Value> items)
{
    xdraft::model::Value list = xdraft::model::Value::array();

    for (std::size_t i = 0; i < items.size(); ++i) {
        items[i]["sep"] = i + 1 < items.size();
        list.push_back(std::move(items[i]));
    }
    tags["has_" + name] = !list.empty();
    tags[name] = std::move(list);
}

static xdraft::model::Value member_tags(const xdraft::model::Member& member, const std::string& owner)
{
    const bool returns = !member.type.empty() && member.type != "void";
    xdraft::model::Value tags = {{"name", member.name}, {"type", member.type}, {"summary", xdraft::generate::one_line(member.summary)},
        {"visibility", member.visibility}, {"abstract", member.isAbstract}, {"static", member.isStatic},
        {"exit", member.exit}, {"owner", owner}, {"returns", returns}};
    std::vector<xdraft::model::Value> params;

    for (const xdraft::model::Param& param: member.params)
        params.push_back({{"name", param.name}, {"type", param.type}, {"summary", ""}});
    add_list(tags, "params", std::move(params));
    return tags;
}

// What an element is called, and its own fields
static xdraft::model::Value identity_tags(const xdraft::model::Element& element, std::string_view project)
{
    const std::string name = xdraft::model::name_of(element.id);
    const std::string module = xdraft::model::module_of(element.id);
    xdraft::model::Value tags = {{"name", name}, {"module", module}, {"id", element.id}, {"kind", element.kind},
        {"summary", xdraft::generate::one_line(element.summary)}, {"project", std::string(project)}, {"snake", xdraft::generate::snake_case(name)},
        {"upper", upper_case(xdraft::generate::snake_case(name))}, {"scope", replaced(module, '/', "::")},
        {"dotted", replaced(element.id, '/', ".")}};

    if (element.fields.is_object())
        for (const auto &[key, value]: element.fields.items())
            tags.emplace(key, value);
    return tags;
}

static void add_members(xdraft::model::Value& tags, const xdraft::model::Element& element, const xdraft::pack::PackSet& packs)
{
    const std::string name = xdraft::model::name_of(element.id);
    const xdraft::pack::NodeType* type = packs.type(element.kind);
    std::set<std::string> kinds = {"field", "method", "param"};
    std::vector<xdraft::model::Value> all;

    if (type != nullptr) kinds.insert(type->members.begin(), type->members.end());
    for (const xdraft::model::Member& member: element.members) {
        kinds.insert(member.kind);
        all.push_back(member_tags(member, name));
    }

    // Empty lists too: a tag of a member must not be found in an outer scope
    for (const std::string& kind: kinds) {
        std::vector<xdraft::model::Value> of_kind;
        for (std::size_t i = 0; i < element.members.size(); ++i)
            if (element.members[i].kind == kind) of_kind.push_back(all[i]);
        add_list(tags, kind + "s", std::move(of_kind));

        for (std::string_view visibility: VISIBILITIES) {
            std::vector<xdraft::model::Value> seen;
            for (std::size_t i = 0; i < element.members.size(); ++i)
                if (element.members[i].kind == kind && element.members[i].visibility == visibility) seen.push_back(all[i]);
            add_list(tags, std::string(visibility) + "_" + kind + "s", std::move(seen));
        }
    }
    for (std::string_view visibility: VISIBILITIES)
        tags["has_" + std::string(visibility)] = std::ranges::any_of(element.members,
            [visibility](const xdraft::model::Member& member) {return member.visibility == visibility;});
    tags["has_abstract"] = std::ranges::any_of(element.members,
        [](const xdraft::model::Member& member) {return member.isAbstract;});
    add_list(tags, "members", std::move(all));
}

// The path from the module `module` to `id`: "./name", "../io/name"
static std::string relative_of(std::string module, const std::string& id)
{
    std::string up;

    while (!module.empty() && (id == module || !xdraft::model::is_under(id, module))) {
        up += "../";
        module = xdraft::model::module_of(module);
    }

    const std::string rest = id.substr(module.empty() ? 0 : module.size() + 1);

    return up.empty() ? "./" + rest : up + rest;
}

static void add_links(xdraft::model::Value& tags, const xdraft::model::Elements& elements,
    const xdraft::model::Element& element, const xdraft::pack::PackSet& packs, std::string_view project)
{
    const std::string module = xdraft::model::module_of(element.id);
    std::vector<xdraft::model::Value> bases;
    std::vector<xdraft::model::Value> interfaces;
    std::vector<xdraft::model::Value> parents;
    std::vector<xdraft::model::Value> uses;
    std::set<std::string> parented;
    std::set<std::string> used;

    for (const xdraft::model::Link& link: element.links) {
        if (link.to == element.id) continue;
        const std::string category = packs.category(link.kind);
        const bool inherits = category == "inheritance";
        if (!inherits && category != "implementation" && category != "dependency") continue;
        if (!(category == "dependency" ? used : parented).insert(link.to).second) continue;

        const auto it = elements.find(link.to);
        xdraft::model::Value item = identity_tags(it == elements.end()
            ? xdraft::model::Element{.id = link.to} : it->second, project);
        item["relative"] = relative_of(module, link.to);
        if (category == "dependency") {
            uses.push_back(std::move(item));
            continue;
        }
        (inherits ? bases : interfaces).push_back(item);
        parents.push_back(std::move(item));
    }

    // A parent is included once: not again as a dependency
    std::erase_if(uses, [&parented](const xdraft::model::Value& item) {return parented.contains(item.value("id", ""));});
    add_list(tags, "bases", std::move(bases));
    add_list(tags, "interfaces", std::move(interfaces));
    add_list(tags, "parents", std::move(parents));
    add_list(tags, "uses", std::move(uses));
}

std::string xdraft::generate::snake_case(std::string_view name)
{
    std::string result;

    for (std::size_t i = 0; i < name.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(name[i]);
        const bool word = std::isalnum(c) || c >= 0x80; // bytes of UTF-8 stay
        if (!word) {
            if (!result.empty() && result.back() != '_') result += '_';
            continue;
        }
        if (std::isupper(c) && i > 0 && !result.empty() && result.back() != '_') {
            const unsigned char before = static_cast<unsigned char>(name[i - 1]);
            const bool after = i + 1 < name.size() && std::islower(static_cast<unsigned char>(name[i + 1]));
            if (std::islower(before) || std::isdigit(before) || (std::isupper(before) && after)) result += '_';
        }
        result += static_cast<char>(std::tolower(c));
    }
    while (result.ends_with('_'))
        result.pop_back();
    return result;
}

xdraft::model::Value xdraft::generate::tags_of(const xdraft::model::Elements& elements, const xdraft::model::Element& element,
    const xdraft::pack::PackSet& packs, std::string_view project)
{
    xdraft::model::Value tags = identity_tags(element, project);

    add_members(tags, element, packs);
    add_links(tags, elements, element, packs, project);
    return tags;
}
