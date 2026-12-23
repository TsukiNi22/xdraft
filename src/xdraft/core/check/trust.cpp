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
##  @file trust.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/check/trust.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/app/settings/Document.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/paths/Paths.hpp>
#include <system_error>

static std::string key_of(const std::filesystem::path& project)
{
    return std::filesystem::weakly_canonical(project).generic_string();
}

std::filesystem::path xdraft::check::trust_file(void) // xstyle: ignore CPP-SINGLE-STATEMENT (x::app stays out of the header)
{
    return x::app::Paths("xdraft").data() / "trust.json";
}

std::optional<std::filesystem::path> xdraft::check::script_file(const std::filesystem::path& project, const std::string& script)
{
    const std::filesystem::path relative = std::filesystem::path(script).lexically_normal();
    std::filesystem::path file = project;
    std::error_code error;

    if (relative.empty() || relative.is_absolute() || relative.has_root_name() || *relative.begin() == "..") return std::nullopt;
    // No link on the way: it could lead out of the project
    for (const std::filesystem::path& part: relative) {
        file /= part;
        if (std::filesystem::is_symlink(file, error)) return std::nullopt;
    }
    if (!std::filesystem::is_regular_file(file, error)) return std::nullopt;
    return file;
}

std::vector<std::string> xdraft::check::script_rules(const xdraft::model::Config& config)
{
    std::vector<std::string> scripts;

    for (const xdraft::model::Rule& rule: config.rules)
        if (rule.kind == "script") scripts.push_back(rule.script);
    return scripts;
}

std::string xdraft::check::hash_of(const std::filesystem::path& script) // xstyle: ignore CPP-SINGLE-STATEMENT (x::security stays out of the header)
{
    return x::security::to_hex(x::security::sha256_file(script));
}

bool xdraft::check::is_trusted(const std::filesystem::path& file, const std::filesystem::path& project,
    const std::string& script, const std::string& hash)
{
    x::app::Document document(file, x::app::Format::Json);

    if (!document.load()) return false;
    const x::app::Value& values = document.values();
    const std::string key = key_of(project);
    // Not the dotted keys of the document: a path holds dots
    if (!values.is_object() || !values.contains(key) || !values.at(key).is_object()) return false;
    const x::app::Value& scripts = values.at(key);
    return scripts.contains(script) && scripts.at(script) == hash;
}

std::vector<std::string> xdraft::check::trust_scripts(const std::filesystem::path& file, const std::filesystem::path& project,
    const xdraft::model::Config& config)
{
    x::app::Document document(file, x::app::Format::Json);
    x::app::Value scripts = x::app::Value::object();
    std::vector<std::string> trusted;

    (void)document.load();
    for (const std::string& script: xdraft::check::script_rules(config)) {
        const std::optional<std::filesystem::path> path = xdraft::check::script_file(project, script);
        if (!path)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
                "not a script of the project folder: " + script);
        scripts[script] = xdraft::check::hash_of(*path);
        trusted.push_back(script);
    }
    document.values()[key_of(project)] = scripts;
    x::app::make_private_folder(file.parent_path());
    document.save();
    return trusted;
}

void xdraft::check::forget_scripts(const std::filesystem::path& file, const std::filesystem::path& project)
{
    x::app::Document document(file, x::app::Format::Json);

    if (!document.load()) return;
    (void)document.values().erase(key_of(project));
    document.save();
}
