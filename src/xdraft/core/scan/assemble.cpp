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
##  @file assemble.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/scan/assemble.hpp"
#include "xdraft/core/scan/files.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <utility>
#include <map>
#include <set>

// A declaration of the map while its references are not links yet
struct Found {
    std::string name;
    std::string scope;
    bool isLocal = false;
    std::string file; // where it is seen from
    std::vector<xdraft::scan::Reference> references;
};

// Elements and what is known of each, by id
struct Draft {
    xdraft::model::Elements elements;
    std::map<std::string, Found, std::less<>> found;
    std::multimap<std::string, std::string, std::less<>> names; // declared name -> ids
};

// The strongest first: one link of dependency per target
static const std::vector<std::string_view> DEPENDENCIES = {"composes", "aggregates", "provides", "renders", "calls", "uses"};

static bool has_member(const xdraft::model::Element& element, const xdraft::model::Member& member)
{
    return std::ranges::any_of(element.members, [&member](const xdraft::model::Member& other) {
        return other.name == member.name && (other.kind == member.kind || (member.kind == "method" && other.kind == "field"));
    });
}

static std::string last_scope(std::string_view scope)
{
    const std::size_t separator = scope.rfind("::");

    return std::string(separator == std::string_view::npos ? scope : scope.substr(separator + 2));
}

// The kind of the loaded packs that says what a declaration is, empty when none does
static std::string kind_of(const xdraft::scan::Declaration& declaration, const xdraft::pack::PackSet& packs)
{
    std::string kind = declaration.kind;
    const bool hasData = std::ranges::any_of(declaration.members,
        [](const xdraft::model::Member& member) {return member.kind == "field";});

    // a typescript interface of data is a record
    if (kind == "interface" && hasData) kind = "struct";
    if (packs.type(kind) != nullptr) return kind;
    if (kind == "component" || kind == "hook") kind = "function";
    else if (kind == "context") kind = "class";
    else return "";
    return packs.type(kind) != nullptr ? kind : "";
}

static void fill_element(xdraft::model::Element& element, const xdraft::scan::Declaration& declaration,
    const xdraft::pack::PackSet& packs)
{
    const xdraft::pack::NodeType* type = packs.type(element.kind);
    const auto accepts = [type](const std::string& kind) { // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        return std::ranges::find(type->members, kind) != type->members.end();
    };

    for (const xdraft::model::Member& member: declaration.members) {
        xdraft::model::Member added = member;
        if (!accepts(added.kind) && added.kind == "prop" && accepts("param")) added.kind = "param";
        if (accepts(added.kind) && !added.name.empty() && !has_member(element, added))
            element.members.push_back(std::move(added));
    }
    const bool hasReturns = std::ranges::any_of(type->fields,
        [](const xdraft::pack::FieldDef& field) {return field.name == "returns";});
    if (hasReturns && !declaration.returns.empty() && declaration.returns != "void")
        element.fields["returns"] = declaration.returns;
}

// The id of a declaration: the one of the same thing seen before, else one that is free
static std::string place(Draft& draft, const xdraft::scan::Declaration& declaration, const std::string& module,
    const std::string& kind)
{
    const std::string prefix = module.empty() ? "" : module + "/";
    const std::string scope = last_scope(declaration.scope);
    std::string id = prefix + xdraft::scan::to_name(declaration.name);

    for (int attempt = 1; ; ++attempt) {
        const auto it = draft.found.find(id);
        if (it == draft.found.end()) return id;
        // a prototype and its definition, the two declarations of a type
        if (it->second.scope == declaration.scope && draft.elements.at(id).kind == kind) return id;
        id = prefix + xdraft::scan::to_name((scope.empty() ? "" : scope + ".") + declaration.name
            + (attempt == 1 && !scope.empty() ? "" : "_" + std::to_string(attempt)));
    }
}

static void declare(Draft& draft, const xdraft::scan::ParsedFile& file, const std::vector<std::string>& strip,
    const xdraft::pack::PackSet& packs, std::size_t& unplaced)
{
    const std::string module = xdraft::scan::module_of_file(file.path, strip);

    for (const xdraft::scan::Declaration& declaration: file.declarations) {
        const std::string kind = kind_of(declaration, packs);
        if (kind.empty()) {
            ++unplaced;
            continue;
        }

        const std::string id = place(draft, declaration, module, kind);
        const bool isNew = !draft.elements.contains(id);
        xdraft::model::Element& element = draft.elements[id];
        Found& found = draft.found[id];
        if (isNew) {
            element.id = id;
            element.kind = kind;
            element.visibility = declaration.isLocal ? "private" : "public";
            element.source = {file.path, declaration.line, "exact"};
            found = {.name = declaration.name, .scope = declaration.scope, .isLocal = declaration.isLocal, .file = file.path};
            draft.names.emplace(declaration.name, id);
        }
        if (!declaration.isExact || !file.isComplete) element.source.confidence = "likely";
        fill_element(element, declaration, packs);
        found.references.insert(found.references.end(), declaration.references.begin(), declaration.references.end());
    }
}

// The element a name means from one place: the same file, then the same module, then the only one
static std::string resolve(const Draft& draft, std::string_view name, const std::string& from, std::string_view how)
{
    const auto [begin, end] = draft.names.equal_range(name);
    const std::string module = xdraft::model::module_of(from);
    const bool isCall = how == "calls";
    std::vector<std::string> near;
    std::vector<std::string> far;

    for (auto it = begin; it != end; ++it) {
        const std::string& id = it->second;
        const std::string& kind = draft.elements.at(id).kind;
        const bool isAction = kind == "function" || kind == "hook" || kind == "component";

        if (id == from || (isCall != isAction && !(how == "renders" && isAction))) continue;
        if (xdraft::model::module_of(id) == module) {
            if (draft.found.at(id).file == draft.found.at(from).file) return id;
            near.push_back(id);
        } else if (!draft.found.at(id).isLocal) {
            far.push_back(id);
        }
    }
    if (near.size() == 1) return near.front();
    return near.empty() && far.size() == 1 ? far.front() : "";
}

static bool fits(const xdraft::pack::LinkType* link, const std::string& from, const std::string& to)
{
    if (link == nullptr) return false;
    if (!link->from.empty() && std::ranges::find(link->from, from) == link->from.end()) return false;
    return link->to.empty() || std::ranges::find(link->to, to) != link->to.end();
}

static std::string link_kind(const std::string& how, const xdraft::model::Element& from, const xdraft::model::Element& to,
    const xdraft::pack::PackSet& packs)
{
    std::string kind = how;

    if (how == "inherits" && to.kind == "interface" && from.kind != "interface") kind = "implements";
    if (fits(packs.link(kind), from.kind, to.kind)) return kind;
    return fits(packs.link("uses"), from.kind, to.kind) ? "uses" : "";
}

static std::size_t rank_of(std::string_view kind)
{
    return static_cast<std::size_t>(std::ranges::find(DEPENDENCIES, kind) - DEPENDENCIES.begin());
}

static void link_elements(Draft& draft, const xdraft::pack::PackSet& packs)
{
    for (auto &[id, element]: draft.elements) {
        std::map<std::string, std::string, std::less<>> bases; // target -> inherits, implements
        std::map<std::string, std::string, std::less<>> uses; // target -> dependency

        for (const xdraft::scan::Reference& reference: draft.found.at(id).references) {
            const std::string target = resolve(draft, reference.name, id, reference.how);
            if (target.empty()) continue;

            const std::string kind = link_kind(reference.how, element, draft.elements.at(target), packs);
            if (kind.empty()) continue;
            if (kind == "inherits" || kind == "implements") {
                bases.emplace(target, kind);
                continue;
            }
            const auto [it, isNew] = uses.emplace(target, kind);
            if (!isNew && rank_of(kind) < rank_of(it->second)) it->second = kind;
        }
        for (const auto &[target, kind]: bases)
            element.links.push_back({kind, target, ""});
        for (const auto &[target, kind]: uses)
            if (!bases.contains(target)) element.links.push_back({kind, target, ""});
    }
}

// The methods written apart from their type: `impl` of Rust, definitions of C++
static void add_to_types(Draft& draft, const xdraft::scan::ParsedFile& file, const std::vector<std::string>& strip,
    const xdraft::pack::PackSet& packs, std::size_t& unplaced)
{
    const std::string module = xdraft::scan::module_of_file(file.path, strip);

    for (const xdraft::scan::Addition& addition: file.additions) {
        const auto [begin, end] = draft.names.equal_range(addition.owner);
        std::vector<std::string> owners;
        for (auto it = begin; it != end; ++it)
            if (draft.elements.at(it->second).kind != "function") owners.push_back(it->second);

        const auto near = std::ranges::find_if(owners,
            [&module](const std::string& id) {return xdraft::model::module_of(id) == module;});
        const std::string owner = near != owners.end() ? *near : (owners.size() == 1 ? owners.front() : "");

        if (!owner.empty()) {
            xdraft::scan::Declaration declaration{.name = addition.owner, .members = addition.members};
            fill_element(draft.elements.at(owner), declaration, packs);
            std::vector<xdraft::scan::Reference>& references = draft.found.at(owner).references;
            references.insert(references.end(), addition.references.begin(), addition.references.end());
            continue;
        }

        // `void space::function()`: the definition of a function of a namespace
        bool isPlaced = false;
        for (const xdraft::model::Member& member: addition.members) {
            const auto [first, last] = draft.names.equal_range(member.name);
            for (auto it = first; it != last; ++it) {
                Found& found = draft.found.at(it->second);
                if (last_scope(found.scope) != addition.owner) continue;
                found.references.insert(found.references.end(), addition.references.begin(), addition.references.end());
                isPlaced = true;
            }
        }
        if (!isPlaced) ++unplaced;
    }
}

xdraft::scan::Assembled xdraft::scan::assemble(const std::vector<xdraft::scan::ParsedFile>& files,
    const std::vector<std::string>& strip, const xdraft::pack::PackSet& packs)
{
    xdraft::scan::Assembled assembled;
    Draft draft;

    // every type is declared before what adds to it
    for (const xdraft::scan::ParsedFile& file: files)
        declare(draft, file, strip, packs, assembled.unplaced);
    for (const xdraft::scan::ParsedFile& file: files)
        add_to_types(draft, file, strip, packs, assembled.unplaced);
    link_elements(draft, packs);
    assembled.elements = std::move(draft.elements);
    return assembled;
}
