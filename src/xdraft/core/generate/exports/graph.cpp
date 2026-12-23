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
##  @file graph.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/exports/exports.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/core/view/tree.hpp"
#include <map>
#include <set>

// The nodes of a graph: an element or a module of the tree, or a target outside of it
struct Graph {
    std::vector<xdraft::view::TreeLine> lines;
    std::map<std::string, std::string, std::less<>> names; // id -> name in the graph
    std::vector<std::string> outside; // targets of links that are no element
    std::set<std::string, std::less<>> linked; // ids an edge starts or ends at
};

static Graph graph_of(const xdraft::model::Elements& elements)
{
    Graph graph{.lines = xdraft::view::tree_lines(elements), .names = {}, .outside = {}, .linked = {}};

    for (const xdraft::view::TreeLine& line: graph.lines)
        graph.names.emplace(line.id, "n" + std::to_string(graph.names.size()));
    for (const auto &[id, element]: elements) {
        for (const xdraft::model::Link& link: element.links) {
            graph.linked.insert(id);
            graph.linked.insert(link.to);
            if (graph.names.emplace(link.to, "n" + std::to_string(graph.names.size())).second) graph.outside.push_back(link.to);
        }
    }
    return graph;
}

static bool holds_others(const Graph& graph, const std::size_t i)
{
    return i + 1 < graph.lines.size() && graph.lines[i + 1].depth > graph.lines[i].depth;
}

static std::string indent(const std::size_t depth)
{
    return std::string((depth + 1) * 2, ' ');
}

// Characters that would end a label or be read as HTML, told by their entity
static std::string mermaid_escaped(std::string_view text)
{
    std::string result;

    for (const char c: text) {
        if (c == '"') result += "#quot;";
        else if (c == '#') result += "#35;";
        else if (c == '<') result += "#lt;";
        else if (c == '>') result += "#gt;";
        else if (c == '|') result += "#124;";
        else result += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
    }
    return result;
}

static std::string dot_escaped(std::string_view text)
{
    std::string result;

    for (const char c: text) {
        if (c == '"' || c == '\\') result += '\\';
        if (c == '\n') result += "\\n";
        else result += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
    }
    return result;
}

static std::string kind_of(const xdraft::model::Elements& elements, const std::string& id)
{
    const auto it = elements.find(id);

    return it == elements.end() ? "" : it->second.kind;
}

static std::string label_of(const xdraft::model::Link& link)
{
    return link.label.empty() ? link.kind : link.kind + ": " + link.label;
}

static std::string dot_edge(const xdraft::model::Link& link, const xdraft::pack::PackSet& packs)
{
    const xdraft::pack::LinkType* type = packs.link(link.kind);
    const std::string head = type != nullptr ? type->head : "arrow";
    std::string attributes = "label=\"" + dot_escaped(label_of(link)) + "\"";

    if (type != nullptr && type->line == "dashed") attributes += ", style=dashed";
    if (head == "triangle") attributes += ", arrowhead=empty";
    else if (head == "diamond") attributes += ", dir=back, arrowtail=diamond"; // at the source: the one that holds
    else attributes += head == "none" ? ", arrowhead=none" : ", arrowhead=vee";
    return attributes;
}

std::string xdraft::exports::mermaid_text(const xdraft::exports::Subject& subject)
{
    const Graph graph = graph_of(subject.elements);
    std::vector<std::size_t> open; // depth of each subgraph open
    std::string text = "flowchart LR\n";

    for (std::size_t i = 0; i < graph.lines.size(); ++i) {
        const xdraft::view::TreeLine& line = graph.lines[i];
        const std::string& name = graph.names.at(line.id);
        while (!open.empty() && open.back() >= line.depth) {
            text += indent(open.back()) + "end\n";
            open.pop_back();
        }
        if (holds_others(graph, i)) {
            text += indent(line.depth) + "subgraph " + name + "[\"" + mermaid_escaped(line.name) + "\"]\n";
            open.push_back(line.depth);
            continue;
        }

        const std::string kind = kind_of(subject.elements, line.id);
        text += indent(line.depth) + name + "[\"" + mermaid_escaped(line.name)
            + (kind.empty() ? "" : "<br/><i>" + mermaid_escaped(kind) + "</i>") + "\"]\n";
    }
    for (; !open.empty(); open.pop_back())
        text += indent(open.back()) + "end\n";

    for (const std::string& id: graph.outside)
        text += indent(0) + graph.names.at(id) + "([\"" + mermaid_escaped(id) + "\"])\n";
    for (const auto &[id, element]: subject.elements) {
        for (const xdraft::model::Link& link: element.links) {
            const xdraft::pack::LinkType* type = subject.packs.link(link.kind);
            const bool dashed = type != nullptr && type->line == "dashed";
            const bool headless = type != nullptr && type->head == "none";
            const std::string arrow = dashed ? (headless ? "-.-" : "-.->") : (headless ? "---" : "-->");
            text += indent(0) + graph.names.at(id) + " " + arrow + "|\"" + mermaid_escaped(label_of(link)) + "\"| "
                + graph.names.at(link.to) + "\n";
        }
    }
    return text;
}

std::string xdraft::exports::dot_text(const xdraft::exports::Subject& subject)
{
    const Graph graph = graph_of(subject.elements);
    std::vector<std::size_t> open; // depth of each cluster open
    std::string text = "digraph \"" + dot_escaped(subject.project) + "\" {\n  compound=true;\n  rankdir=LR;\n  node [shape=box];\n";

    for (std::size_t i = 0; i < graph.lines.size(); ++i) {
        const xdraft::view::TreeLine& line = graph.lines[i];
        const std::string& name = graph.names.at(line.id);
        while (!open.empty() && open.back() >= line.depth) {
            text += indent(open.back()) + "}\n";
            open.pop_back();
        }
        if (holds_others(graph, i)) {
            text += indent(line.depth) + "subgraph cluster_" + name + " {\n" + indent(line.depth) + "  label=\""
                + dot_escaped(line.name) + "\";\n";
            open.push_back(line.depth);
            // A cluster is no node: the edges of a module need one inside
            if (graph.linked.contains(line.id))
                text += indent(line.depth) + "  " + name + " [label=\"" + dot_escaped(line.name) + "\", shape=plaintext];\n";
            continue;
        }

        const std::string kind = kind_of(subject.elements, line.id);
        text += indent(line.depth) + name + " [label=\"" + dot_escaped(line.name)
            + (kind.empty() ? "" : "\\n" + dot_escaped(kind)) + "\"];\n";
    }
    for (; !open.empty(); open.pop_back())
        text += indent(open.back()) + "}\n";

    for (const std::string& id: graph.outside)
        text += indent(0) + graph.names.at(id) + " [label=\"" + dot_escaped(id) + "\", style=dashed];\n";
    for (const auto &[id, element]: subject.elements)
        for (const xdraft::model::Link& link: element.links)
            text += indent(0) + graph.names.at(id) + " -> " + graph.names.at(link.to) + " [" + dot_edge(link, subject.packs) + "];\n";
    return text + "}\n";
}
