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
##  @file codec.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <array>

static constexpr std::array<std::string_view, 4> LEVELS = {"none", "read", "propose", "write"};

[[noreturn]] static void wrong(std::string_view where, const std::string& what)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, std::string(where) + ": " + what);
}

std::string xdraft::model::text_of(const xdraft::model::Value& object, const char* key, std::string_view where, const std::string& fallback)
{
    const auto it = object.find(key);

    if (it == object.end() || it->is_null()) return fallback;
    if (!it->is_string()) wrong(where, std::string("'") + key + "' must be a string");
    return it->get<std::string>();
}

std::vector<std::string> xdraft::model::texts_of(const xdraft::model::Value& object, const char* key, std::string_view where)
{
    const auto it = object.find(key);
    std::vector<std::string> texts;

    if (it == object.end() || it->is_null()) return texts;
    if (!it->is_array()) wrong(where, std::string("'") + key + "' must be a list of strings");
    for (const xdraft::model::Value& value: *it) {
        if (!value.is_string()) wrong(where, std::string("'") + key + "' must be a list of strings");
        texts.push_back(value.get<std::string>());
    }
    return texts;
}

bool xdraft::model::flag_of(const xdraft::model::Value& object, const char* key, std::string_view where)
{
    const auto it = object.find(key);

    if (it == object.end() || it->is_null()) return false;
    if (!it->is_boolean()) wrong(where, std::string("'") + key + "' must be true or false");
    return it->get<bool>();
}

// The list of objects of a key, empty when absent
static xdraft::model::Value list_of(const xdraft::model::Value& object, const char* key, std::string_view where)
{
    const auto it = object.find(key);

    if (it == object.end() || it->is_null()) return xdraft::model::Value::array();
    if (!it->is_array() || !std::ranges::all_of(*it, [](const xdraft::model::Value& v) {return v.is_object();}))
        wrong(where, std::string("'") + key + "' must be a list of tables");
    return *it;
}

static void put(xdraft::model::Value& object, const char* key, const std::string& text)
{
    if (!text.empty()) object[key] = text;
}

xdraft::model::Value xdraft::model::to_value(const xdraft::model::Member& member)
{
    xdraft::model::Value value = {{"name", member.name}, {"kind", member.kind}};

    put(value, "type", member.type);
    if (member.visibility != "public") put(value, "visibility", member.visibility);
    put(value, "summary", member.summary);
    put(value, "exit", member.exit);
    for (const xdraft::model::Param& param: member.params)
        value["params"].push_back({{"name", param.name}, {"type", param.type}});
    if (member.isAbstract) value["abstract"] = true;
    if (member.isStatic) value["static"] = true;
    return value;
}

xdraft::model::Value xdraft::model::to_value(const xdraft::model::Link& link)
{
    xdraft::model::Value value = {{"kind", link.kind}, {"to", link.to}};

    put(value, "label", link.label);
    return value;
}

xdraft::model::Value xdraft::model::to_value(const xdraft::model::Element& element)
{
    xdraft::model::Value value = {{"kind", element.kind}};

    put(value, "summary", element.summary);
    if (element.visibility != "public") put(value, "visibility", element.visibility);
    if (!element.tags.empty()) value["tags"] = element.tags;
    if (!element.fields.empty()) value["fields"] = element.fields;
    for (const xdraft::model::Member& member: element.members)
        value["members"].push_back(xdraft::model::to_value(member));
    for (const xdraft::model::Link& link: element.links)
        value["links"].push_back(xdraft::model::to_value(link));
    if (!element.source.file.empty()) {
        value["source"] = {{"file", element.source.file}, {"line", element.source.line}};
        put(value, "confidence", element.source.confidence);
    }
    return value;
}

xdraft::model::Value xdraft::model::to_value(const xdraft::model::Elements& elements)
{
    xdraft::model::Value value = xdraft::model::Value::object();

    for (const auto &[id, element]: elements)
        value[id] = xdraft::model::to_value(element);
    return value;
}

xdraft::model::Member xdraft::model::member_from(const xdraft::model::Value& value, std::string_view where)
{
    xdraft::model::Member member;

    if (!value.is_object()) wrong(where, "a member must be a table");
    member.name = xdraft::model::text_of(value, "name", where);
    if (member.name.empty()) wrong(where, "a member needs a 'name'");
    member.kind = xdraft::model::text_of(value, "kind", where, "field");
    member.type = xdraft::model::text_of(value, "type", where);
    member.visibility = xdraft::model::text_of(value, "visibility", where, "public");
    member.summary = xdraft::model::text_of(value, "summary", where);
    member.exit = xdraft::model::text_of(value, "exit", where);
    for (const xdraft::model::Value& param: list_of(value, "params", where))
        member.params.push_back({xdraft::model::text_of(param, "name", where), xdraft::model::text_of(param, "type", where)});
    member.isAbstract = xdraft::model::flag_of(value, "abstract", where);
    member.isStatic = xdraft::model::flag_of(value, "static", where);
    return member;
}

xdraft::model::Link xdraft::model::link_from(const xdraft::model::Value& value, std::string_view where)
{
    xdraft::model::Link link;

    if (!value.is_object()) wrong(where, "a link must be a table");
    link.kind = xdraft::model::text_of(value, "kind", where);
    link.to = xdraft::model::text_of(value, "to", where);
    link.label = xdraft::model::text_of(value, "label", where);
    if (link.kind.empty() || link.to.empty()) wrong(where, "a link needs 'kind' and 'to'");
    return link;
}

xdraft::model::Element xdraft::model::element_from(std::string_view id, const xdraft::model::Value& value)
{
    xdraft::model::Element element;

    if (!value.is_object()) wrong(id, "an element must be a table");
    element.id = id;
    element.kind = xdraft::model::text_of(value, "kind", id);
    if (element.kind.empty()) wrong(id, "an element needs a 'kind'");
    element.summary = xdraft::model::text_of(value, "summary", id);
    element.visibility = xdraft::model::text_of(value, "visibility", id, "public");
    element.tags = xdraft::model::texts_of(value, "tags", id);
    if (const auto it = value.find("fields"); it != value.end() && !it->is_null()) {
        if (!it->is_object()) wrong(id, "'fields' must be a table");
        element.fields = *it;
    }
    for (const xdraft::model::Value& member: list_of(value, "members", id))
        element.members.push_back(xdraft::model::member_from(member, id));
    for (const xdraft::model::Value& link: list_of(value, "links", id))
        element.links.push_back(xdraft::model::link_from(link, id));
    if (const auto it = value.find("source"); it != value.end() && it->is_object()) {
        element.source.file = xdraft::model::text_of(*it, "file", id);
        element.source.line = it->value("line", 0u);
        element.source.confidence = xdraft::model::text_of(value, "confidence", id);
    }
    return element;
}

xdraft::model::Elements xdraft::model::elements_from(const xdraft::model::Value& value)
{
    xdraft::model::Elements elements;

    if (!value.is_object()) wrong("elements", "not a table");
    for (const auto &[id, child]: value.items()) {
        xdraft::model::check_id(id);
        elements.emplace(id, xdraft::model::element_from(id, child));
    }
    return elements;
}

xdraft::model::Rule xdraft::model::rule_from(const xdraft::model::Value& value, std::string_view where)
{
    static constexpr std::array<std::string_view, 6> KINDS = {"forbid", "require", "max", "name", "field", "script"};
    xdraft::model::Rule rule;

    rule.id = xdraft::model::text_of(value, "id", where);
    rule.kind = xdraft::model::text_of(value, "kind", where);
    if (std::ranges::find(KINDS, rule.kind) == KINDS.end()) wrong(where, "unknown rule kind '" + rule.kind + "'");
    if (rule.id.empty()) rule.id = rule.kind;
    rule.from = xdraft::model::text_of(value, "from", where, "**");
    rule.to = xdraft::model::text_of(value, "to", where, "**");
    rule.link = xdraft::model::text_of(value, "link", where);
    rule.type = xdraft::model::text_of(value, "type", where);
    rule.field = xdraft::model::text_of(value, "field", where);
    rule.pattern = xdraft::model::text_of(value, "pattern", where);
    rule.script = xdraft::model::text_of(value, "script", where);
    rule.severity = xdraft::model::text_of(value, "severity", where, "error");
    rule.message = xdraft::model::text_of(value, "message", where);
    if (const auto it = value.find("limit"); it != value.end()) {
        if (!it->is_number_integer()) wrong(where, "'limit' must be a number");
        rule.limit = it->get<std::int64_t>();
    }
    return rule;
}

xdraft::model::Config xdraft::model::config_from(const xdraft::model::Value& value, std::string_view where)
{
    xdraft::model::Config config;

    if (value.value("format", 0) != 1) wrong(where, "unsupported format, this version reads format = 1");
    config.name = xdraft::model::text_of(value, "name", where);
    config.packs = xdraft::model::texts_of(value, "packs", where);
    config.externals = xdraft::model::texts_of(value, "externals", where);
    if (const auto it = value.find("mcp"); it != value.end() && it->is_object())
        config.level = xdraft::model::level_from(xdraft::model::text_of(*it, "level", where, "propose"));
    if (const auto it = value.find("link"); it != value.end() && it->is_object()) {
        config.linkPath = xdraft::model::text_of(*it, "path", where);
        config.exclude = xdraft::model::texts_of(*it, "exclude", where);
        config.strip = xdraft::model::texts_of(*it, "strip", where);
    }
    for (const xdraft::model::Value& layer: list_of(value, "layers", where))
        config.layers.push_back({xdraft::model::text_of(layer, "name", where),
            xdraft::model::texts_of(layer, "modules", where), xdraft::model::texts_of(layer, "denied", where)});
    for (const xdraft::model::Value& rule: list_of(value, "rules", where))
        config.rules.push_back(xdraft::model::rule_from(rule, where));
    return config;
}

std::string_view xdraft::model::level_name(const xdraft::model::McpLevel level) // xstyle: ignore CPP-SINGLE-STATEMENT (the table is private to this file)
{
    return LEVELS[static_cast<std::size_t>(level)];
}

xdraft::model::McpLevel xdraft::model::level_from(std::string_view name)
{
    const auto it = std::ranges::find(LEVELS, name);

    if (it == LEVELS.end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "MCP level must be none, read, propose or write: '" + std::string(name) + "'");
    return static_cast<xdraft::model::McpLevel>(it - LEVELS.begin());
}
