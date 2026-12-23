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
##  @file Context.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/check/Context.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <cctype>

static bool is_start(const char c)
{
    return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_';
}

static bool is_part(const char c)
{
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
}

std::vector<std::string> xdraft::check::type_names(std::string_view text)
{
    std::vector<std::string> names;
    std::size_t i = 0;

    while (i < text.size()) {
        if (!is_part(text[i])) {
            ++i;
            continue;
        }
        const std::size_t start = i;
        const bool quoted = start > 0 && text[start - 1] == '\''; // lifetime or literal
        while (i < text.size()) {
            if (is_part(text[i])) ++i;
            else if (text.substr(i).starts_with("::") && i + 2 < text.size() && is_start(text[i + 2])) i += 2;
            else if (text[i] == '.' && i + 1 < text.size() && is_start(text[i + 1])) ++i;
            else break;
        }
        if (is_start(text[start]) && !quoted) names.emplace_back(text.substr(start, i - start));
    }
    return names;
}

std::vector<std::string> xdraft::check::types_of(const xdraft::model::Element& element)
{
    std::vector<std::string> types;

    for (const xdraft::model::Member& member: element.members) {
        if (!member.type.empty()) types.push_back(member.type);
        for (const xdraft::model::Param& param: member.params)
            if (!param.type.empty()) types.push_back(param.type);
    }
    if (element.fields.contains("returns") && element.fields.at("returns").is_string())
        types.push_back(element.fields.at("returns").get<std::string>());
    return types;
}

// "a::b.c" -> "a/b/c"
static std::string path_of(std::string_view name)
{
    std::string path;

    for (std::size_t i = 0; i < name.size(); ++i) {
        if (name.substr(i).starts_with("::")) {
            path += '/';
            ++i;
        } else
            path += name[i] == '.' ? '/' : name[i];
    }
    return path;
}

std::string xdraft::check::Context::resolve(std::string_view name, std::string_view module) const
{
    const std::string path = path_of(name);
    const auto it = this->_names.find(xdraft::model::name_of(path));
    std::string found;
    int best = -1;

    if (it == this->_names.end()) return "";
    // The closest one: same module, then same top module, then the first
    for (const std::string& id: it->second) {
        if (id != path && !id.ends_with("/" + path)) continue;
        const int score = xdraft::model::module_of(id) == module ? 2
            : xdraft::model::top_module(id) == xdraft::model::top_module(std::string(module) + "/x") ? 1 : 0;
        if (score > best) {
            best = score;
            found = id;
        }
    }
    return found;
}

bool xdraft::check::Context::isKnownType(std::string_view name) const
{
    if (name.size() == 1 && std::isupper(static_cast<unsigned char>(name.front())) != 0) return true;
    if (this->_packs.isBuiltin(name) || std::ranges::find(this->_config.externals, name) != this->_config.externals.end()) return true;
    return !this->resolve(name, "").empty();
}

const std::vector<xdraft::check::Edge>& xdraft::check::Context::edges(std::string_view id) const
{
    static const std::vector<xdraft::check::Edge> none;
    const auto it = this->_edges.find(id);

    return it == this->_edges.end() ? none : it->second;
}

void xdraft::check::Context::indexEdges_(const xdraft::model::Element& element)
{
    const std::string module = xdraft::model::module_of(element.id);
    std::vector<xdraft::check::Edge>& edges = this->_edges[element.id];

    for (const xdraft::model::Link& link: element.links) {
        const std::string category = this->_packs.category(link.kind);
        if (category != "note" && this->_elements.contains(link.to)) edges.push_back({link.to, link.kind, category});
    }
    for (const std::string& text: xdraft::check::types_of(element))
        for (const std::string& name: xdraft::check::type_names(text)) {
            if (this->_packs.isBuiltin(name)) continue;
            const std::string to = this->resolve(name, module);
            if (to.empty() || to == element.id) continue;
            if (std::ranges::any_of(edges, [&to](const xdraft::check::Edge& edge) {return edge.kind == "type" && edge.to == to;})) continue;
            edges.push_back({to, "type", "dependency"});
        }
}

xdraft::check::Context::Context(const xdraft::model::Elements& elements, const xdraft::model::Config& config,
    const xdraft::pack::PackSet& packs)
: _elements{elements}, _config{config}, _packs{packs}
{
    for (const auto &[id, element]: elements)
        if (element.kind != xdraft::model::MODULE_KIND) this->_names[xdraft::model::name_of(id)].push_back(id);
    for (const auto &[_, element]: elements)
        this->indexEdges_(element);
}
