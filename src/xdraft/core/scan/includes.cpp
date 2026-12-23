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
##  @file includes.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/scan/assemble.hpp"
#include "xdraft/core/check/graph.hpp"
#include "xdraft/core/scan/files.hpp"
#include <filesystem>
#include <algorithm>
#include <set>
#include <map>

using Files = std::set<std::string, std::less<>>;

static std::string joined(std::string_view folder, std::string_view path)
{
    return (std::filesystem::path(folder) / path).lexically_normal().generic_string();
}

// The only file that is `path`, or ends with it: an include folder of the build
static std::string ending_with(const Files& files, std::string_view path)
{
    const std::string tail = "/" + std::string(path);
    std::string found;

    if (files.contains(path)) return std::string(path);
    for (const std::string& file: files) {
        if (!file.ends_with(tail)) continue;
        if (!found.empty()) return "";
        found = file;
    }
    return found;
}

static std::string from_c(const Files& files, const std::string& folder, std::string_view include)
{
    if (include.size() < 3) return "";

    const std::string_view path = include.substr(1, include.size() - 2);
    const std::string beside = joined(folder, path);

    if (include.front() == '"' && files.contains(beside)) return beside;
    return ending_with(files, path);
}

// `a.b`, `.b`, `..a`: a module file, or the package
static std::string from_python(const Files& files, const std::string& folder, std::string_view include)
{
    std::size_t dots = 0;
    std::string base = folder;

    while (dots < include.size() && include.at(dots) == '.')
        ++dots;
    include.remove_prefix(dots);
    for (std::size_t i = 1; i < dots; ++i)
        base = std::filesystem::path(base).parent_path().generic_string();

    std::string path(include);
    std::ranges::replace(path, '.', '/');
    if (dots > 0) path = path.empty() ? base : joined(base, path);
    for (const std::string& candidate: {path + ".py", joined(path, "__init__.py")}) {
        const std::string found = dots > 0 ? (files.contains(candidate) ? candidate : "") : ending_with(files, candidate);
        if (!found.empty()) return found;
    }
    return "";
}

// Only a path: a name is a package
static std::string from_script(const Files& files, const std::string& folder, std::string_view include)
{
    if (!include.starts_with('.')) return "";

    const std::string path = joined(folder, include);
    for (const std::string_view suffix: {"", ".ts", ".tsx", ".js", ".jsx", ".mjs", "/index.ts", "/index.tsx", "/index.js"})
        if (files.contains(path + std::string(suffix))) return path + std::string(suffix);
    return "";
}

// Rust modules may use each other: no cycle to report
std::vector<std::vector<std::string>> xdraft::scan::include_cycles(const std::vector<xdraft::scan::ParsedFile>& files)
{
    std::vector<std::vector<std::string>> cycles;
    xdraft::check::Adjacency graph;
    Files known;

    for (const xdraft::scan::ParsedFile& file: files)
        known.insert(file.path);
    for (const xdraft::scan::ParsedFile& file: files) {
        const std::string folder = std::filesystem::path(file.path).parent_path().generic_string();

        for (const std::string& include: file.includes) {
            std::string target;
            if (file.language == "c" || file.language == "cpp") target = from_c(known, folder, include);
            else if (file.language == "python") target = from_python(known, folder, include);
            else if (file.language != "rust") target = from_script(known, folder, include);
            if (!target.empty() && target != file.path) graph[file.path].insert(target);
        }
    }
    for (const std::vector<std::string>& component: xdraft::check::cycles_of(graph))
        cycles.push_back(xdraft::check::cycle_path(graph, component));
    return cycles;
}
