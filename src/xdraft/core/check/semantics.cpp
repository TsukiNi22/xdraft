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
##  @file semantics.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/model/operations.hpp"
#include "xdraft/core/check/passes.hpp"
#include "xdraft/core/check/graph.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <set>

using Findings = std::vector<xdraft::check::Finding>;

static xdraft::check::Adjacency graph_of(const xdraft::check::Context& context, const std::set<std::string>& categories)
{
    xdraft::check::Adjacency graph;

    for (const auto &[id, _]: context.elements())
        for (const xdraft::check::Edge& edge: context.edges(id))
            if (categories.contains(edge.category)) graph[id].insert(edge.to);
    return graph;
}

static void report(Findings& findings, const xdraft::check::Adjacency& graph, const std::vector<std::string>& cycle,
    const char* severity, const char* code, const std::string& title)
{
    const std::vector<std::string> path = xdraft::check::cycle_path(graph, cycle);

    findings.push_back({severity, code, cycle.front(), title + ": " + xdraft::check::path_text(path),
        {cycle.begin() + 1, cycle.end()}});
}

static void check_cycles(const xdraft::check::Context& context, Findings& findings)
{
    const xdraft::check::Adjacency bases = graph_of(context, {"inheritance", "implementation"});
    const std::vector<std::vector<std::string>> inherited = xdraft::check::cycles_of(bases);
    const xdraft::check::Adjacency elements = graph_of(context, {"dependency", "inheritance", "implementation"});
    xdraft::check::Adjacency modules;

    for (const std::vector<std::string>& cycle: inherited)
        report(findings, bases, cycle, "error", "inheritance-cycle", "inheritance cycle");
    for (const std::vector<std::string>& cycle: xdraft::check::cycles_of(elements)) {
        if (cycle.size() < 2 || std::ranges::find(inherited, cycle) != inherited.end()) continue;
        report(findings, elements, cycle, "warning", "cycle", "dependency cycle");
    }

    // A module depends on what its content depends on, a module and the ones inside it are one
    for (const auto &[id, element]: context.elements()) {
        const std::string from = element.kind == xdraft::model::MODULE_KIND ? id : xdraft::model::module_of(id);
        for (const xdraft::check::Edge& edge: context.edges(id)) {
            const auto target = context.elements().find(edge.to);
            if (target == context.elements().end()) continue;
            const std::string to = target->second.kind == xdraft::model::MODULE_KIND ? edge.to : xdraft::model::module_of(edge.to);
            if (from.empty() || to.empty() || xdraft::model::is_under(from, to) || xdraft::model::is_under(to, from)) continue;
            modules[from].insert(to);
        }
    }
    for (const std::vector<std::string>& cycle: xdraft::check::cycles_of(modules))
        report(findings, modules, cycle, "error", "module-cycle", "cycle between modules");
}

static bool has_exit(const xdraft::model::Element& element)
{
    if (element.fields.contains("exit") && element.fields.at("exit").is_string() && !element.fields.at("exit").get<std::string>().empty())
        return true;
    return std::ranges::any_of(element.members, [](const xdraft::model::Member& member) {return !member.exit.empty();});
}

static void check_recursion(const xdraft::check::Context& context, Findings& findings)
{
    const xdraft::check::Adjacency calls = graph_of(context, {"call"});

    for (const std::vector<std::string>& cycle: xdraft::check::cycles_of(calls)) {
        if (std::ranges::any_of(cycle, [&context](const std::string& id) {return has_exit(context.elements().at(id));})) continue;
        report(findings, calls, cycle, "warning", "recursion", "recursion without a declared exit");
    }
}

// Every base of `id`, nearest first, each once (cycles are stopped)
static std::vector<std::string> bases_of(const xdraft::check::Context& context, const std::string& id)
{
    std::vector<std::string> bases = {id};
    std::set<std::string> seen = {id};

    for (std::size_t i = 0; i < bases.size(); ++i) {
        const std::string current = bases[i];
        for (const xdraft::check::Edge& edge: context.edges(current))
            if ((edge.category == "inheritance" || edge.category == "implementation") && seen.insert(edge.to).second)
                bases.push_back(edge.to);
    }
    bases.erase(bases.begin());
    return bases;
}

static bool is_interface(const xdraft::check::Context& context, const xdraft::model::Element& element)
{
    const xdraft::pack::NodeType* type = context.packs().type(element.kind);

    return type != nullptr && type->isInterface;
}

/*
 * A concrete element provides every method of its interfaces and every abstract method of its bases, itself
 * or through a base that has it with a body
*/
static void check_methods(const xdraft::check::Context& context, const xdraft::model::Element& element,
    const std::vector<std::string>& bases, Findings& findings)
{
    std::set<std::string> provided;
    std::set<std::string> reported;

    if (is_interface(context, element)) return;
    if (std::ranges::any_of(element.members, [](const xdraft::model::Member& member) {return member.isAbstract;})) return;
    for (const xdraft::model::Member& member: element.members)
        if (member.kind == "method") provided.insert(xdraft::model::signature_of(member));
    for (const std::string& id: bases) {
        const xdraft::model::Element& base = context.elements().at(id);
        if (is_interface(context, base)) continue;
        for (const xdraft::model::Member& member: base.members)
            if (member.kind == "method" && !member.isAbstract) provided.insert(xdraft::model::signature_of(member));
    }
    for (const std::string& id: bases) {
        const xdraft::model::Element& base = context.elements().at(id);
        const bool contract = is_interface(context, base);
        for (const xdraft::model::Member& member: base.members) {
            if (member.kind != "method" || member.isStatic || (!contract && !member.isAbstract)) continue;
            const std::string signature = xdraft::model::signature_of(member);
            if (!provided.contains(signature) && reported.insert(signature).second)
                findings.push_back({"error", "missing-method", element.id, "does not provide " + signature + " of " + id, {id}});
        }
    }
}

static void check_inheritance(const xdraft::check::Context& context, Findings& findings)
{
    for (const auto &[id, element]: context.elements()) {
        const std::vector<std::string> bases = bases_of(context, id);
        if (bases.empty()) continue;
        for (const xdraft::check::Edge& edge: context.edges(id)) {
            if (edge.category != "inheritance" && edge.category != "implementation") continue;
            const xdraft::model::Element& base = context.elements().at(edge.to);
            if (base.fields.contains("final") && base.fields.at("final") == true)
                findings.push_back({"error", "final-base", id, "inherits " + edge.to + " which is final", {edge.to}});
            if (is_interface(context, element) && !is_interface(context, base))
                findings.push_back({"error", "interface-base", id,
                    "an interface can't inherit the " + base.kind + " " + edge.to, {edge.to}});
        }
        check_methods(context, element, bases, findings);
    }
}

void xdraft::check::check_semantics(const xdraft::check::Context& context, Findings& findings)
{
    check_cycles(context, findings);
    check_recursion(context, findings);
    check_inheritance(context, findings);
}
