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
##  @file github.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#define _Exception
#define _SManip
#include <utils/utils.hpp>
#include "xdraft/core/generate/exports/github.hpp"
#include "xdraft/core/model/ModelType.hpp"
#include "xdraft/core/generate/files.hpp"
#include <x/app/paths/files.hpp>
#include <x/app/paths/Paths.hpp>
#include <algorithm>
#include <chrono>
#include <cctype>
#include <format>

static constexpr std::chrono::seconds GH_TIMEOUT{60};

static bool plain(const char c)
{
    return std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.';
}

// '/' kept between the folders
static std::string url_encoded(std::string_view text)
{
    std::string result;

    for (const char c: text)
        if (plain(c) || c == '/') result += c;
        else result += std::format("%{:02X}", static_cast<unsigned char>(c));
    return result;
}

static std::string api_path(const xdraft::exports::Destination& destination)
{
    return "repos/" + destination.repository + "/contents/" + url_encoded(destination.path);
}

static std::string failure(const x::app::CommandResult& result)
{
    if (result.code == -1) return result.timedOut ? "gh did not answer in time" : "gh did not run: is it installed?";
    return result.output.substr(0, 600);
}

xdraft::exports::Destination xdraft::exports::destination_of(std::string_view text, std::string_view branch)
{
    const std::size_t colon = text.find(':');
    const std::string_view repository = text.substr(0, colon);
    const std::size_t slash = repository.find('/');
    const std::string_view path = colon == std::string_view::npos ? "" : text.substr(colon + 1);
    const auto name = [](std::string_view part) { // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        return !part.empty() && part != "." && part != ".." && std::ranges::all_of(part, plain);
    };

    if (slash == std::string_view::npos || !name(repository.substr(0, slash)) || !name(repository.substr(slash + 1))
        || !xdraft::generate::inside_path(path))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "a destination of GitHub is owner/repository:folder/file, got: " + std::string(text));
    return {.repository = std::string(repository), .path = std::string(path), .branch = std::string(branch)};
}

xdraft::exports::Gh xdraft::exports::default_gh(void)
{
    return [](const std::vector<std::string>& args) {
        return x::app::run_command("gh", args, {.timeout = GH_TIMEOUT});
    };
}

std::optional<std::string> xdraft::exports::remote_version(const xdraft::exports::Destination& destination,
    const xdraft::exports::Gh& gh)
{
    const std::string query = destination.branch.empty() ? "" : "?ref=" + url_encoded(destination.branch);
    x::app::CommandResult result = gh({"api", api_path(destination) + query, "--jq", ".sha"});

    if (result.code != 0 && result.output.find("HTTP 404") != std::string::npos) return std::nullopt;
    if (result.code != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "GitHub: " + failure(result));
    result.output.erase(result.output.find_last_not_of(" \r\n") + 1);
    return result.output;
}

void xdraft::exports::upload(const xdraft::exports::Destination& destination, const std::string& content,
    const std::optional<std::string>& replaces, const xdraft::exports::Gh& gh)
{
    const utils::smanip::codec::Base64Codec codec;
    const std::filesystem::path body = x::app::Paths("xdraft").data() / "upload.json";
    xdraft::model::Value value = {{"message", "xdraft: export " + destination.path}, {"content", codec.encode(content)}};

    if (replaces) value["sha"] = *replaces;
    if (!destination.branch.empty()) value["branch"] = destination.branch;

    // In a file: the standard input of a program is small out of Linux
    x::app::write_file(body, value.dump(), x::app::Access::Private);
    const x::app::CommandResult result = gh({"api", "--method", "PUT", api_path(destination), "--input", body.string(),
        "--jq", ".commit.sha"});
    std::error_code error;
    std::filesystem::remove(body, error);

    if (result.code != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "GitHub: " + failure(result));
}
