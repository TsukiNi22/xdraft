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

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/generate/files.hpp"
#include <algorithm>
#include <cstdio>
#include <cerrno>
#include <string>
#include <ranges>

// No folder of `path` below `folder` is a link or a file: what is written stays in the folder
static bool clear_way(const std::filesystem::path& folder, const std::filesystem::path& path)
{
    std::filesystem::path part = folder;
    std::error_code error;

    for (const std::filesystem::path& segment: path.parent_path()) {
        part /= segment;
        const std::filesystem::file_status status = std::filesystem::symlink_status(part, error);
        if (std::filesystem::is_symlink(status)) return false;
        if (std::filesystem::exists(status) && !std::filesystem::is_directory(status)) return false;
    }
    return true;
}

// false: a file was there, made between the check and now included
static bool create_file(const std::filesystem::path& path, const std::string& content)
{
    std::FILE* file = std::fopen(path.string().c_str(), "wbx"); // x: fails when the file is there

    if (file == nullptr && errno == EEXIST) return false;
    if (file == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "can't create " + path.string());

    const bool written = std::fwrite(content.data(), 1, content.size(), file) == content.size();

    if (std::fclose(file) != 0 || !written)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "can't write " + path.string());
    return true;
}

bool xdraft::generate::inside_path(std::string_view path)
{
    if (path.empty() || path.front() == '/' || path.back() == '/') return false;
    if (path.find_first_of("\\:") != std::string_view::npos || path.find('\0') != std::string_view::npos) return false;
    return std::ranges::none_of(std::views::split(path, '/'), [](const auto& part) { // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        const std::string_view segment(part.begin(), part.end());
        return segment.empty() || segment == "." || segment == "..";
    });
}

void xdraft::generate::check_output_folder(const xdraft::model::Project& project, const std::filesystem::path& folder)
{
    std::error_code error;

    if (project.config.linkPath.empty()) return;

    const std::filesystem::path linked = std::filesystem::weakly_canonical(project.folder / project.config.linkPath, error);
    const std::filesystem::path target = std::filesystem::weakly_canonical(std::filesystem::absolute(folder), error);
    const std::filesystem::path relative = target.lexically_relative(linked);

    if (!relative.empty() && *relative.begin() != "..")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "the linked project is only read: choose a folder outside of " + linked.string());
}

xdraft::generate::Written xdraft::generate::write_new(const std::vector<xdraft::generate::GeneratedFile>& files,
    const std::filesystem::path& folder)
{
    xdraft::generate::Written result;
    std::error_code error;

    for (const xdraft::generate::GeneratedFile& file: files) {
        if (!xdraft::generate::inside_path(file.path))
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
                "not a path of the folder: " + file.path);
        const std::filesystem::path relative(file.path);
        const std::filesystem::path target = folder / relative;
        if (!clear_way(folder, relative)) {
            result.refused.push_back(file.path);
            continue;
        }
        if (std::filesystem::exists(std::filesystem::symlink_status(target, error))) {
            result.kept.push_back(file.path);
            continue;
        }
        std::filesystem::create_directories(target.parent_path(), error);
        if (error)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write,
                "can't create " + target.parent_path().string() + ": " + error.message());
        (create_file(target, file.content) ? result.written : result.kept).push_back(file.path);
    }
    return result;
}
