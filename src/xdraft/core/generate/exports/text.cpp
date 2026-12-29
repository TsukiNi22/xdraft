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
##  @file text.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/exports/exports.hpp"
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/generate/tags.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/core/view/tree.hpp"

static constexpr std::string_view TREE_STEP = "    ";

// Characters XML 1.0 has no way to write are left out
static std::string escaped(std::string_view text)
{
    std::string result;

    for (const char c: text) {
        if (c == '&') result += "&amp;";
        else if (c == '<') result += "&lt;";
        else if (c == '>') result += "&gt;";
        else if (c == '"') result += "&quot;";
        else if (c == '\n') result += "&#10;";
        else if (static_cast<unsigned char>(c) >= 0x20 || c == '\t') result += c;
    }
    return result;
}

static std::string attribute(std::string_view name, std::string_view value)
{
    return " " + std::string(name) + "=\"" + escaped(value) + "\"";
}

static std::string xml_member(const xdraft::model::Member& member)
{
    std::string text = "    <member" + attribute("kind", member.kind) + attribute("name", member.name)
        + attribute("type", member.type) + attribute("visibility", member.visibility)
        + attribute("abstract", member.isAbstract ? "true" : "false") + attribute("static", member.isStatic ? "true" : "false");

    if (!member.exit.empty()) text += attribute("exit", member.exit);
    if (member.summary.empty() && member.params.empty()) return text + "/>\n";
    text += ">\n";
    if (!member.summary.empty()) text += "      <summary>" + escaped(member.summary) + "</summary>\n";
    for (const xdraft::model::Param& param: member.params)
        text += "      <param" + attribute("name", param.name) + attribute("type", param.type) + "/>\n";
    return text + "    </member>\n";
}

std::string xdraft::exports::json_text(const xdraft::exports::Subject& subject)
{
    const xdraft::model::Value value = {{"project", std::string(subject.project)},
        {"elements", xdraft::model::to_value(subject.elements)}};

    return value.dump(2) + "\n";
}

std::string xdraft::exports::xml_text(const xdraft::exports::Subject& subject)
{
    std::string text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<design" + attribute("project", subject.project) + ">\n";

    for (const auto &[id, element]: subject.elements) {
        text += "  <element" + attribute("id", id) + attribute("kind", element.kind) + attribute("visibility", element.visibility)
            + ">\n";
        if (!element.summary.empty()) text += "    <summary>" + escaped(element.summary) + "</summary>\n";
        for (const std::string& tag: element.tags)
            text += "    <tag>" + escaped(tag) + "</tag>\n";
        if (element.fields.is_object())
            for (const auto &[key, value]: element.fields.items())
                text += "    <field" + attribute("name", key) + ">"
                    + escaped(value.is_string() ? value.get<std::string>() : value.dump()) + "</field>\n";
        for (const xdraft::model::Member& member: element.members)
            text += xml_member(member);
        for (const xdraft::model::Link& link: element.links)
            text += "    <link" + attribute("kind", link.kind) + attribute("to", link.to) + attribute("label", link.label) + "/>\n";
        text += "  </element>\n";
    }
    return text + "</design>\n";
}

std::string xdraft::exports::tree_text(const xdraft::exports::Subject& subject)
{
    std::string text = std::string(subject.project) + "\n";

    for (const xdraft::view::TreeLine& line: xdraft::view::tree_lines(subject.elements)) {
        std::string indent;
        for (std::size_t i = 0; i <= line.depth; ++i)
            indent += TREE_STEP;

        const auto it = subject.elements.find(line.id);
        if (it == subject.elements.end()) {
            text += indent + line.name + "/\n"; // a module of an id, not declared
            continue;
        }

        const xdraft::model::Element& element = it->second;
        const std::string inner = indent + std::string(TREE_STEP);
        text += indent + (element.kind == xdraft::model::MODULE_KIND ? line.name + "/" : element.kind + " " + line.name) + "\n";
        if (!element.summary.empty()) text += inner + "# " + xdraft::generate::one_line(element.summary) + "\n";
        for (const xdraft::model::Member& member: element.members)
            text += inner + xdraft::model::member_text(member) + "\n";
        for (const xdraft::model::Link& link: element.links)
            text += inner + link.kind + " " + link.to + (link.label.empty() ? "" : " : " + link.label) + "\n";
    }
    return text;
}
