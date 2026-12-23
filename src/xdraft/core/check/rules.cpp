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
##  @file rules.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/check/passes.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <regex>
#include <set>

using Findings = std::vector<xdraft::check::Finding>;

static bool matches(const std::string& glob, const std::string& id)
{
    return glob.empty() || xdraft::model::glob_match(glob, id);
}

static void add(Findings& findings, const xdraft::model::Rule& rule, const std::string& element, const std::string& fallback,
    const std::vector<std::string>& others = {})
{
    findings.push_back({rule.severity, rule.kind, element,
        (rule.message.empty() ? fallback : rule.message) + " [rule " + rule.id + "]", others});
}

static void check_forbid(const xdraft::check::Context& context, const xdraft::model::Rule& rule, const std::string& id, Findings& findings)
{
    std::set<std::string> reported;

    for (const xdraft::check::Edge& edge: context.edges(id)) {
        if (!rule.link.empty() && edge.kind != rule.link) continue;
        if (matches(rule.to, edge.to) && reported.insert(edge.to).second)
            add(findings, rule, id, "must not depend on " + edge.to, {edge.to});
    }
}

static void check_require(const xdraft::check::Context& context, const xdraft::model::Rule& rule, const std::string& id, Findings& findings)
{
    const bool found = std::ranges::any_of(context.edges(id), [&rule](const xdraft::check::Edge& edge) {
        return (rule.link.empty() || edge.kind == rule.link) && matches(rule.to, edge.to);
    });

    if (!found)
        add(findings, rule, id, "needs a " + (rule.link.empty() ? std::string("link") : "'" + rule.link + "' link")
            + " to " + (rule.to.empty() ? std::string("an element") : rule.to));
}

static void check_max(const xdraft::check::Context& context, const xdraft::model::Rule& rule, const std::string& id, Findings& findings)
{
    std::set<std::string> targets;

    for (const xdraft::check::Edge& edge: context.edges(id))
        targets.insert(edge.to);
    if (static_cast<std::int64_t>(targets.size()) > rule.limit)
        add(findings, rule, id, std::to_string(targets.size()) + " dependencies, at most " + std::to_string(rule.limit));
}

static void check_field(const xdraft::model::Rule& rule, const xdraft::model::Element& element, Findings& findings)
{
    bool empty = false;

    if (rule.field == "summary") empty = element.summary.empty();
    else if (!element.fields.contains(rule.field)) empty = true;
    else empty = element.fields.at(rule.field).is_string() && element.fields.at(rule.field).get<std::string>().empty();
    if (empty) add(findings, rule, element.id, "'" + rule.field + "' is empty");
}

static void check_rule(const xdraft::check::Context& context, const xdraft::model::Rule& rule, Findings& findings)
{
    static constexpr std::size_t PATTERN_LIMIT = 256; // a pattern of a pack is not trusted
    std::regex pattern;

    if (rule.kind == "name") {
        try {
            if (rule.pattern.size() > PATTERN_LIMIT) throw std::regex_error(std::regex_constants::error_space);
            pattern = std::regex(rule.pattern);
        } catch (const std::regex_error&) {
            findings.push_back({"error", "invalid-rule", "", "rule " + rule.id + ": invalid pattern", {}});
            return;
        }
    }
    for (const auto &[id, element]: context.elements()) {
        if (element.kind == xdraft::model::MODULE_KIND && rule.type != xdraft::model::MODULE_KIND) continue;
        if (!rule.type.empty() && element.kind != rule.type) continue;
        if (!matches(rule.from, id)) continue;
        if (rule.kind == "forbid") check_forbid(context, rule, id, findings);
        else if (rule.kind == "require") check_require(context, rule, id, findings);
        else if (rule.kind == "max") check_max(context, rule, id, findings);
        else if (rule.kind == "field") check_field(rule, element, findings);
        else if (rule.kind == "name" && !std::regex_match(xdraft::model::name_of(id), pattern))
            add(findings, rule, id, "the name does not match " + rule.pattern);
    }
}

static const xdraft::model::Layer* layer_of(const std::vector<xdraft::model::Layer>& layers, const std::string& id)
{
    for (const xdraft::model::Layer& layer: layers)
        for (const std::string& glob: layer.modules)
            if (xdraft::model::glob_match(glob, id)) return &layer;
    return nullptr;
}

static void check_layers(const xdraft::check::Context& context, Findings& findings)
{
    const std::vector<xdraft::model::Layer>& layers = context.config().layers;

    for (const auto &[id, _]: context.elements()) {
        const xdraft::model::Layer* layer = layer_of(layers, id);
        std::set<std::string> reported;
        if (layer == nullptr) continue;
        for (const xdraft::check::Edge& edge: context.edges(id)) {
            const xdraft::model::Layer* target = layer_of(layers, edge.to);
            if (target == nullptr || std::ranges::find(layer->denied, target->name) == layer->denied.end()) continue;
            if (reported.insert(edge.to).second)
                findings.push_back({"error", "layer", id,
                    "the layer '" + layer->name + "' must not depend on '" + target->name + "' (" + edge.to + ")", {edge.to}});
        }
    }
}

void xdraft::check::check_rules(const xdraft::check::Context& context, Findings& findings)
{
    check_layers(context, findings);
    for (const xdraft::model::Rule& rule: context.config().rules)
        if (rule.kind != "script") check_rule(context, rule, findings);
    for (const xdraft::model::Rule& rule: context.packs().rules())
        check_rule(context, rule, findings);
}
