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
##  @file PackSet.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/pack/PackSet.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/ids.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/environment.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/paths/Paths.hpp>
#include <system_error>
#include <algorithm>
#include <format>
#include <set>

static constexpr std::uintmax_t FILE_LIMIT = 1024 * 1024; // of one pack
static constexpr std::size_t NEEDS_LIMIT = 64; // packs of one project

// What `packs new` writes, {0} is the name of the pack
static constexpr std::string_view FIRST_PACK = R"(# A custom node pack of this project. Format: FORMAT.md of xdraft, "Node packs"
name = "{0}"
title = "{0}"
version = "1"
requires = []

[[types]]
name = "{0}_node"
title = "{0} node"
tone = "info"

[[types.fields]]
name = "owner"
type = "string"
title = "Owner"

[[links]]
name = "{0}_link"
title = "{0} link"
category = "dependency"
head = "arrow"
)";

[[noreturn]] static void fail(const utils::exception::InternalCode code, const std::string& what)
{
    throw utils::exception::ErrorException(code, what);
}

static std::string one_of(const xdraft::model::Value& object, const char* key, std::string_view where,
    const std::vector<std::string_view>& values)
{
    const std::string value = xdraft::model::text_of(object, key, where, std::string(values.front()));

    if (std::ranges::find(values, value) == values.end())
        fail(utils::exception::InternalCode::Parser, std::string(where) + ": unknown " + key + " '" + value + "'");
    return value;
}

static std::string name_of(const xdraft::model::Value& object, std::string_view where)
{
    const std::string name = xdraft::model::text_of(object, "name", where);

    if (!xdraft::model::valid_name(name)) fail(utils::exception::InternalCode::Parser, std::string(where) + ": invalid name '" + name + "'");
    return name;
}

static const xdraft::model::Value& tables_of(const xdraft::model::Value& object, const char* key, std::string_view where)
{
    static const xdraft::model::Value none = xdraft::model::Value::array();

    if (!object.contains(key)) return none;
    const xdraft::model::Value& value = object.at(key);
    if (!value.is_array() || !std::ranges::all_of(value, [](const xdraft::model::Value& entry) {return entry.is_object();}))
        fail(utils::exception::InternalCode::Parser, std::string(where) + ": '" + key + "' must be a list of tables");
    return value;
}

static xdraft::pack::NodeType node_type_from(const xdraft::model::Value& value, std::string_view where)
{
    xdraft::pack::NodeType type;

    type.name = name_of(value, where);
    type.title = xdraft::model::text_of(value, "title", where, type.name);
    type.tone = one_of(value, "tone", where, {"muted", "accent", "info", "ok", "warn", "normal"});
    type.members = xdraft::model::texts_of(value, "members", where);
    type.isInterface = xdraft::model::flag_of(value, "interface", where);
    type.isModule = xdraft::model::flag_of(value, "module", where);
    for (const xdraft::model::Value& field: tables_of(value, "fields", where))
        type.fields.push_back({
            .name = name_of(field, where),
            .type = one_of(field, "type", where, {"string", "bool", "int"}),
            .title = xdraft::model::text_of(field, "title", where),
        });
    return type;
}

static xdraft::pack::LinkType link_type_from(const xdraft::model::Value& value, std::string_view where)
{
    return {
        .name = name_of(value, where),
        .title = xdraft::model::text_of(value, "title", where, xdraft::model::text_of(value, "name", where)),
        .from = xdraft::model::texts_of(value, "from", where),
        .to = xdraft::model::texts_of(value, "to", where),
        .category = one_of(value, "category", where, {"dependency", "inheritance", "implementation", "call", "note"}),
        .line = one_of(value, "line", where, {"solid", "dashed"}),
        .head = one_of(value, "head", where, {"arrow", "triangle", "diamond", "none"}),
        .isSingle = xdraft::model::flag_of(value, "single", where),
    };
}

xdraft::pack::Pack xdraft::pack::load_pack(const std::filesystem::path& file)
{
    const std::string where = file.filename().string();
    std::error_code error;

    if (!std::filesystem::is_regular_file(file, error)) fail(utils::exception::InternalCode::Read, "no such pack file: " + file.string());
    if (std::filesystem::file_size(file, error) > FILE_LIMIT) fail(utils::exception::InternalCode::OutOfBounds, "pack too large: " + file.string());

    x::app::Document document(file, x::app::Format::Toml);
    (void)document.load();
    const xdraft::model::Value& values = document.values();
    xdraft::pack::Pack pack;

    pack.name = name_of(values, where);
    pack.title = xdraft::model::text_of(values, "title", where, pack.name);
    pack.version = xdraft::model::text_of(values, "version", where, "1");
    pack.needs = xdraft::model::texts_of(values, "requires", where);
    pack.builtins = xdraft::model::texts_of(values, "builtins", where);
    pack.file = file;
    for (const xdraft::model::Value& type: tables_of(values, "types", where))
        pack.types.push_back(node_type_from(type, where));
    for (const xdraft::model::Value& link: tables_of(values, "links", where))
        pack.links.push_back(link_type_from(link, where));
    for (const xdraft::model::Value& entry: tables_of(values, "templates", where))
        pack.templates.push_back({
            .type = xdraft::model::text_of(entry, "type", where),
            .path = xdraft::model::text_of(entry, "path", where),
            .content = xdraft::model::text_of(entry, "content", where),
        });
    for (const xdraft::model::Value& rule: tables_of(values, "rules", where)) {
        pack.rules.push_back(xdraft::model::rule_from(rule, where));
        // A pack can come from anyone: it never names a script
        if (pack.rules.back().kind == "script") fail(utils::exception::InternalCode::Parser, where + ": a pack can't declare a script rule");
    }
    return pack;
}

std::vector<std::filesystem::path> xdraft::pack::pack_files(const std::filesystem::path& folder)
{
    std::vector<std::filesystem::path> files;
    std::error_code error;

    std::filesystem::recursive_directory_iterator it(folder, error);
    for (; !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error)) {
        if (it.depth() >= 1) it.disable_recursion_pending();
        if (!it->is_symlink(error) && it->is_regular_file(error) && it->path().extension() == ".toml") files.push_back(it->path());
    }
    std::ranges::sort(files);
    return files;
}

std::vector<std::filesystem::path> xdraft::pack::builtin_folders(void)
{
    const std::optional<std::string> forced = x::app::process_environment()("XDRAFT_PACKS");
    const std::filesystem::path binary = x::app::executable_path().parent_path();
    std::vector<std::filesystem::path> folders;

    if (forced) return {std::filesystem::path(*forced)};
    folders.push_back(binary.parent_path() / "share" / "xdraft" / "packs"); // installed
    folders.push_back(binary / "packs"); // Windows archive
    #ifdef XDRAFT_SOURCE_PACKS
        folders.emplace_back(XDRAFT_SOURCE_PACKS); // build from the sources, not installed
    #endif
    return folders;
}

std::vector<std::filesystem::path> xdraft::pack::project_folders(const std::filesystem::path& project)
{
    std::vector<std::filesystem::path> folders = {project / "packs"};

    for (std::filesystem::path& folder: xdraft::pack::builtin_folders())
        folders.push_back(std::move(folder));
    return folders;
}

// First folder that holds a readable pack of this name
void xdraft::pack::PackSet::load_(const std::string& name, const std::vector<std::filesystem::path>& folders,
    std::vector<std::string>& asked)
{
    std::string broken;

    if (std::ranges::find(asked, name) != asked.end()) return; // loaded, or a loop of needs
    if (asked.size() >= NEEDS_LIMIT) return;
    asked.push_back(name);
    for (const std::filesystem::path& folder: folders) {
        for (const std::filesystem::path& file: xdraft::pack::pack_files(folder)) {
            if (file.stem() != name) continue;
            try {
                xdraft::pack::Pack pack = xdraft::pack::load_pack(file);
                if (pack.name != name) fail(utils::exception::InternalCode::Parser, file.string() + ": the name differs from the file name");
                for (const std::string& need: pack.needs)
                    this->load_(need, folders, asked);
                this->_packs.push_back(std::move(pack));
                return;
            } catch (const utils::exception::IException& e) {
                broken = e.info();
            }
        }
    }
    this->_problems.push_back("pack '" + name + "': " + (broken.empty() ? "not found" : broken));
}

xdraft::pack::PackSet::PackSet(const std::vector<std::string>& names, const std::vector<std::filesystem::path>& folders)
{
    std::vector<std::string> asked;

    this->load_("base", folders, asked);
    for (const std::string& name: names)
        this->load_(name, folders, asked);
}

const xdraft::pack::NodeType* xdraft::pack::PackSet::type(std::string_view name) const
{
    for (auto it = this->_packs.rbegin(); it != this->_packs.rend(); ++it)
        for (const xdraft::pack::NodeType& type: it->types)
            if (type.name == name) return &type;
    return nullptr;
}

const xdraft::pack::LinkType* xdraft::pack::PackSet::link(std::string_view name) const
{
    for (auto it = this->_packs.rbegin(); it != this->_packs.rend(); ++it)
        for (const xdraft::pack::LinkType& link: it->links)
            if (link.name == name) return &link;
    return nullptr;
}

std::vector<const xdraft::pack::NodeType*> xdraft::pack::PackSet::types(void) const
{
    std::vector<const xdraft::pack::NodeType*> types;
    std::set<std::string_view> seen;

    for (const xdraft::pack::Pack& pack: this->_packs)
        for (const xdraft::pack::NodeType& type: pack.types)
            if (seen.insert(type.name).second) types.push_back(this->type(type.name));
    return types;
}

std::vector<const xdraft::pack::LinkType*> xdraft::pack::PackSet::links(void) const
{
    std::vector<const xdraft::pack::LinkType*> links;
    std::set<std::string_view> seen;

    for (const xdraft::pack::Pack& pack: this->_packs)
        for (const xdraft::pack::LinkType& link: pack.links)
            if (seen.insert(link.name).second) links.push_back(this->link(link.name));
    return links;
}

std::vector<xdraft::model::Rule> xdraft::pack::PackSet::rules(void) const
{
    std::vector<xdraft::model::Rule> rules;

    for (const xdraft::pack::Pack& pack: this->_packs)
        rules.insert(rules.end(), pack.rules.begin(), pack.rules.end());
    return rules;
}

std::vector<const xdraft::pack::Template*> xdraft::pack::PackSet::templates(std::string_view type, std::string_view name) const
{
    std::vector<const xdraft::pack::Template*> found;

    for (auto it = this->_packs.rbegin(); it != this->_packs.rend() && found.empty(); ++it) {
        if (!name.empty() && it->name != name) continue;
        for (const xdraft::pack::Template& entry: it->templates)
            if (entry.type == type) found.push_back(&entry);
    }
    return found;
}

std::string xdraft::pack::PackSet::category(std::string_view link) const
{
    const xdraft::pack::LinkType* type = this->link(link);

    return type == nullptr ? "dependency" : type->category;
}

bool xdraft::pack::PackSet::isBuiltin(std::string_view name) const
{
    for (const xdraft::pack::Pack& pack: this->_packs)
        for (const std::string& builtin: pack.builtins) {
            if (builtin == name) return true;
            if (builtin.ends_with("*") && name.starts_with(std::string_view(builtin).substr(0, builtin.size() - 1))) return true;
        }
    return false;
}

std::string xdraft::pack::import_pack(const std::filesystem::path& project, const std::filesystem::path& file, const bool force)
{
    const xdraft::pack::Pack pack = xdraft::pack::load_pack(file);
    const std::filesystem::path to = project / "packs" / (pack.name + ".toml");
    std::error_code error;

    if (!force && std::filesystem::exists(to, error))
        fail(utils::exception::InternalCode::InvalidAction, "the project already has a pack '" + pack.name + "'");
    x::app::write_file(to, x::app::read_file(file).value_or(""), x::app::Access::Shared);
    return pack.name;
}

void xdraft::pack::export_pack(const xdraft::pack::PackSet& packs, std::string_view name, const std::filesystem::path& to)
{
    const auto it = std::ranges::find_if(packs.packs(), [name](const xdraft::pack::Pack& pack) {return pack.name == name;});
    std::error_code error;

    if (it == packs.packs().end()) fail(utils::exception::InternalCode::UnknownId, "no such pack: " + std::string(name));
    if (std::filesystem::exists(to, error)) fail(utils::exception::InternalCode::InvalidAction, "the file exists: " + to.string());
    x::app::write_file(to, x::app::read_file(it->file).value_or(""), x::app::Access::Shared);
}

std::filesystem::path xdraft::pack::create_pack(const std::filesystem::path& project, std::string_view name)
{
    const std::string pack(name);
    const std::filesystem::path to = project / "packs" / (pack + ".toml");
    std::error_code error;

    if (!xdraft::model::valid_name(name) || name == "base")
        fail(utils::exception::InternalCode::InvalidArgument, "invalid pack name: " + pack);
    if (std::filesystem::exists(to, error)) fail(utils::exception::InternalCode::InvalidAction, "the file exists: " + to.string());
    x::app::write_file(to, std::format(FIRST_PACK, pack), x::app::Access::Shared);
    return to;
}

std::vector<std::string> xdraft::pack::enabled_packs(std::vector<std::string> packs, const std::vector<std::string>& names,
    const std::vector<std::filesystem::path>& folders)
{
    const xdraft::pack::PackSet added(names, folders);

    if (!added.problems().empty()) fail(utils::exception::InternalCode::UnknownId, added.problems().front());
    for (const std::string& name: names)
        if (name != "base" && std::ranges::find(packs, name) == packs.end()) packs.push_back(name);
    return packs;
}

std::vector<std::string> xdraft::pack::disabled_pack(std::vector<std::string> packs, std::string_view name)
{
    if (std::erase(packs, name) == 0) fail(utils::exception::InternalCode::UnknownId, "the project does not name the pack '" + std::string(name) + "'");
    return packs;
}
