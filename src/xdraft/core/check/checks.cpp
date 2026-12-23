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
##  @file checks.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/check/checks.hpp"
#include "xdraft/core/check/passes.hpp"
#include "xdraft/core/check/graph.hpp"
#include <algorithm>
#include <tuple>

static int rank_of(const std::string& severity)
{
    if (severity == "error") return 0;
    return severity == "warning" ? 1 : 2;
}

// Found by the scan: the files are not elements, the element of the first one carries the finding
static void check_includes(const xdraft::model::Project& project, std::vector<xdraft::check::Finding>& findings)
{
    for (const std::vector<std::string>& cycle: project.cycles) {
        const auto it = std::ranges::find_if(project.map,
            [&cycle](const std::pair<const std::string, xdraft::model::Element>& entry) {return entry.second.source.file == cycle.front();});
        findings.push_back({"warning", "include-cycle", it == project.map.end() ? std::string() : it->first,
            "files include each other: " + xdraft::check::path_text(cycle), {}});
    }
}

std::vector<xdraft::check::Finding> xdraft::check::run_checks(const xdraft::model::Project& project,
    const xdraft::pack::PackSet& packs, const xdraft::check::Options& options)
{
    const xdraft::model::Elements& elements = options.view == "map" ? project.map : project.design;
    const xdraft::check::Context context(elements, project.config, packs);
    std::vector<xdraft::check::Finding> findings;

    xdraft::check::check_structure(context, findings);
    xdraft::check::check_semantics(context, findings);
    xdraft::check::check_rules(context, findings);
    xdraft::check::check_scripts(context, project.folder, options, findings);
    if (options.view == "map") check_includes(project, findings);
    std::ranges::stable_sort(findings, [](const xdraft::check::Finding& a, const xdraft::check::Finding& b) {
        return std::make_tuple(rank_of(a.severity), a.element) < std::make_tuple(rank_of(b.severity), b.element);
    });
    return findings;
}

std::size_t xdraft::check::count_of(const std::vector<xdraft::check::Finding>& findings, std::string_view severity)
{
    return static_cast<std::size_t>(std::ranges::count_if(findings,
        [severity](const xdraft::check::Finding& finding) {return finding.severity == severity;}));
}

std::string xdraft::check::findings_text(const std::vector<xdraft::check::Finding>& findings)
{
    std::string text;

    for (const xdraft::check::Finding& finding: findings)
        text += finding.severity + " " + finding.code + (finding.element.empty() ? "" : " " + finding.element)
            + ": " + finding.message + "\n";
    return text + std::to_string(xdraft::check::count_of(findings, "error")) + " error(s), "
        + std::to_string(xdraft::check::count_of(findings, "warning")) + " warning(s), "
        + std::to_string(xdraft::check::count_of(findings, "info")) + " info(s)\n";
}

xdraft::model::Value xdraft::check::to_value(const std::vector<xdraft::check::Finding>& findings)
{
    xdraft::model::Value result = xdraft::model::Value::array();

    for (const xdraft::check::Finding& finding: findings) {
        xdraft::model::Value entry = {{"severity", finding.severity}, {"code", finding.code}, {"message", finding.message}};
        if (!finding.element.empty()) entry["element"] = finding.element;
        if (!finding.others.empty()) entry["others"] = finding.others;
        result.push_back(std::move(entry));
    }
    return result;
}
