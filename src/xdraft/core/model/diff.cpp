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
##  @file diff.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/model/operations.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/diff.hpp"
#include <algorithm>

static std::string value_text(const xdraft::model::Value& value)
{
    return value.is_string() ? value.get<std::string>() : value.dump();
}

static std::string link_text(const xdraft::model::Link& link)
{
    return link.kind + " " + link.to + (link.label.empty() ? "" : " (" + link.label + ")");
}

static void compare_text(std::vector<std::string>& details, const char* name, const std::string& from, const std::string& to)
{
    if (from != to) details.push_back(std::string(name) + ": '" + from + "' -> '" + to + "'");
}

static void compare_fields(std::vector<std::string>& details, const xdraft::model::Value& from, const xdraft::model::Value& to)
{
    for (const auto &[key, value]: from.items()) {
        if (!to.contains(key)) details.push_back("field " + key + " removed");
        else if (to.at(key) != value) details.push_back("field " + key + ": " + value_text(value) + " -> " + value_text(to.at(key)));
    }
    for (const auto &[key, value]: to.items())
        if (!from.contains(key)) details.push_back("field " + key + " added: " + value_text(value));
}

static void compare_members(std::vector<std::string>& details, const xdraft::model::Element& from, const xdraft::model::Element& to)
{
    const auto find = [](const std::vector<xdraft::model::Member>& members, const std::string& signature) { // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        return std::ranges::find_if(members, [&signature](const xdraft::model::Member& member) {
            return xdraft::model::signature_of(member) == signature;
        });
    };

    for (const xdraft::model::Member& member: from.members) {
        const std::string signature = xdraft::model::signature_of(member);
        const auto it = find(to.members, signature);
        if (it == to.members.end()) details.push_back("member " + signature + " removed");
        else if (*it != member) details.push_back("member " + signature + " changed");
    }
    for (const xdraft::model::Member& member: to.members) {
        const std::string signature = xdraft::model::signature_of(member);
        if (find(from.members, signature) == from.members.end()) details.push_back("member " + signature + " added");
    }
}

static std::vector<std::string> compare(const xdraft::model::Element& from, const xdraft::model::Element& to)
{
    std::vector<std::string> details;

    compare_text(details, "kind", from.kind, to.kind);
    compare_text(details, "summary", from.summary, to.summary);
    compare_text(details, "visibility", from.visibility, to.visibility);
    if (from.tags != to.tags) details.push_back("tags changed");
    compare_fields(details, from.fields, to.fields);
    compare_members(details, from, to);
    for (const xdraft::model::Link& link: from.links)
        if (std::ranges::find(to.links, link) == to.links.end()) details.push_back("link removed: " + link_text(link));
    for (const xdraft::model::Link& link: to.links)
        if (std::ranges::find(from.links, link) == from.links.end()) details.push_back("link added: " + link_text(link));
    if (details.empty()) details.push_back("order or source changed");
    return details;
}

std::vector<xdraft::model::Difference> xdraft::model::differences(const xdraft::model::Elements& from, const xdraft::model::Elements& to)
{
    std::vector<xdraft::model::Difference> result;

    for (const auto &[id, change]: xdraft::model::changes_between(from, to)) {
        if (!change.before) result.push_back({id, "added", {}});
        else if (!change.after) result.push_back({id, "removed", {}});
        else result.push_back({id, "changed", compare(*change.before, *change.after)});
    }
    return result;
}

std::vector<std::string> xdraft::model::diff_lines(const std::vector<xdraft::model::Difference>& differences)
{
    std::vector<std::string> lines;

    for (const xdraft::model::Difference& difference: differences) {
        if (difference.change == "added") lines.push_back("+ " + difference.id);
        else if (difference.change == "removed") lines.push_back("- " + difference.id);
        for (const std::string& detail: difference.details)
            lines.push_back("~ " + difference.id + ": " + detail);
    }
    return lines;
}

xdraft::model::Value xdraft::model::to_value(const std::vector<xdraft::model::Difference>& differences)
{
    xdraft::model::Value result = xdraft::model::Value::array();

    for (const xdraft::model::Difference& difference: differences) {
        xdraft::model::Value entry = {{"id", difference.id}, {"change", difference.change}};
        if (!difference.details.empty()) entry["details"] = difference.details;
        result.push_back(std::move(entry));
    }
    return result;
}
