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
##  @file files.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/scan/TreeSitterParser.hpp"
#include "xdraft/core/scan/files.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <cctype>
#include <array>
#include <map>
#include <set>

// A folder that holds one of these was made by a tool: no source of the project
static const std::array<std::string_view, 3> MADE_MARKS = {"CMakeCache.txt", "CACHEDIR.TAG", "pyvenv.cfg"};
static const std::array<std::string_view, 3> DEPENDENCY_FOLDERS = {"node_modules", "__pycache__", "vendor"};

static bool is_excluded(const std::string& relative, const std::vector<std::string>& exclude)
{
    return std::ranges::any_of(exclude, [&relative](const std::string& glob) {
        return xdraft::model::glob_match(glob, relative);
    });
}

static bool is_left_out(const std::filesystem::path& folder)
{
    const std::string name = folder.filename().string();
    std::error_code error;

    if (name.starts_with('.') || name.ends_with(".xdraft")) return true;
    if (std::ranges::find(DEPENDENCY_FOLDERS, name) != DEPENDENCY_FOLDERS.end()) return true;
    return std::ranges::any_of(MADE_MARKS, [&](std::string_view mark) {return std::filesystem::exists(folder / mark, error);});
}

xdraft::scan::Collected xdraft::scan::collect_sources(const std::filesystem::path& root,
    const std::vector<std::string>& exclude)
{
    xdraft::scan::Collected collected;
    std::error_code error;

    if (!std::filesystem::is_directory(root, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no folder to scan: " + root.string());

    auto it = std::filesystem::recursive_directory_iterator(root,
        std::filesystem::directory_options::skip_permission_denied, error);
    for (; !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error)) {
        const std::filesystem::path& path = it->path();
        const std::string relative = path.lexically_relative(root).generic_string();

        // a link may leave the linked folder, or loop
        if (it->is_symlink(error)) continue;
        if (it->is_directory(error)) {
            if (is_left_out(path) || is_excluded(relative, exclude)) it.disable_recursion_pending();
            continue;
        }
        if (!it->is_regular_file(error) || is_excluded(relative, exclude)) continue;

        const std::string_view language = xdraft::scan::language_of(path.extension().string());
        if (language.empty() || relative.ends_with(".min.js") || relative.ends_with(".d.ts")) continue;
        if (it->file_size(error) > XDRAFT_SCAN_FILE_LIMIT) {
            collected.skipped.push_back(relative);
            continue;
        }
        if (collected.files.size() >= XDRAFT_SCAN_FILES_LIMIT) {
            collected.isTruncated = true;
            break;
        }
        collected.files.push_back({path, relative, std::string(language)});
    }
    if (error)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, root.string() + ": " + error.message());
    std::ranges::sort(collected.files, {}, &xdraft::scan::SourceFile::relative);
    return collected;
}

std::vector<std::string> xdraft::scan::languages_of(const xdraft::scan::Collected& collected)
{
    std::map<std::string, std::size_t> counts;
    std::vector<std::string> languages;

    for (const xdraft::scan::SourceFile& file: collected.files)
        ++counts[file.language];
    for (const auto &[language, _]: counts)
        languages.push_back(language);
    std::ranges::stable_sort(languages, [&counts](const std::string& a, const std::string& b) {
        return counts.at(a) > counts.at(b);
    });
    return languages;
}

std::vector<std::string> xdraft::scan::guess_strip(const xdraft::scan::Collected& collected)
{
    std::map<std::string, std::set<std::string>> inside; // of a root folder: what it holds ("" for its files)
    std::vector<std::string> strip;

    for (const xdraft::scan::SourceFile& file: collected.files) {
        const std::size_t first = file.relative.find('/');
        if (first == std::string::npos) continue;

        const std::size_t second = file.relative.find('/', first + 1);
        inside[file.relative.substr(0, first)].insert(second == std::string::npos ? std::string()
            : file.relative.substr(first + 1, second - first - 1));
    }
    for (const std::string& folder: {std::string("include"), std::string("src"), std::string("lib")}) {
        const auto it = inside.find(folder);
        if (it == inside.end()) continue;
        // one folder named after the project: part of the prefix
        if (it->second.size() == 1 && !it->second.begin()->empty()) strip.push_back(folder + "/" + *it->second.begin());
        else strip.push_back(folder);
    }
    return strip;
}

std::string xdraft::scan::to_name(std::string_view text)
{
    std::string name;

    for (const char c: text) {
        const bool isKept = std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '+' || c == '~' || c == '-';
        name += isKept ? c : '_';
        if (name.size() == 63) break;
    }
    if (name.empty() || (!std::isalpha(static_cast<unsigned char>(name.front())) && name.front() != '_'))
        name.insert(0, "_");
    while (name.ends_with('.'))
        name.back() = '_';
    if (!xdraft::model::valid_name(name)) name = name.substr(0, 61) + "_x"; // reserved: CON, _module...
    return name;
}

std::string xdraft::scan::module_of_file(std::string_view relative, const std::vector<std::string>& strip)
{
    std::string_view folders = relative.substr(0, relative.rfind('/') == std::string_view::npos ? 0 : relative.rfind('/'));
    std::size_t removed = 0;
    std::string module;

    for (const std::string& prefix: strip)
        if (folders.starts_with(prefix) && (folders.size() == prefix.size() || folders.at(prefix.size()) == '/'))
            removed = std::max(removed, prefix.size());
    folders.remove_prefix(removed);
    while (!folders.empty()) {
        const std::size_t separator = folders.find('/');
        const std::string_view folder = folders.substr(0, separator);

        folders.remove_prefix(separator == std::string_view::npos ? folders.size() : separator + 1);
        if (folder.empty()) continue;
        if (!module.empty()) module += '/';
        module += xdraft::scan::to_name(folder);
    }
    return module;
}
