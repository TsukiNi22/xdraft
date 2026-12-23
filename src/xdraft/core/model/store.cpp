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
##  @file store.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/store.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/ids.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <algorithm>
#include <format>
#include <set>

static constexpr std::string_view PROJECT_FILE = "project.toml";
static constexpr std::string_view MODULE_FILE = "_module.toml";
static constexpr std::size_t ELEMENT_LIMIT = 20000; // of one view

[[noreturn]] static void fail(const utils::exception::InternalCode code, const std::string& what)
{
    throw utils::exception::ErrorException(code, what);
}

static std::filesystem::path element_file(const std::filesystem::path& root, const xdraft::model::Element& element)
{
    if (element.kind == xdraft::model::MODULE_KIND) return root / element.id / MODULE_FILE;
    return root / (element.id + ".toml");
}

// Parents of every element, with default values when they have no _module.toml
static void add_implicit_modules(xdraft::model::Elements& elements)
{
    std::set<std::string> modules;

    for (const auto &[id, element]: elements)
        for (std::string module = xdraft::model::module_of(id); !module.empty(); module = xdraft::model::module_of(module))
            modules.insert(module);
    for (const std::string& module: modules) {
        const auto it = elements.find(module);
        if (it == elements.end())
            elements.emplace(module, xdraft::model::Element{.id = module, .kind = std::string(xdraft::model::MODULE_KIND)});
        else if (it->second.kind != xdraft::model::MODULE_KIND)
            fail(utils::exception::InternalCode::Parser, "'" + module + "' is both an element and a module");
    }
}

static xdraft::model::Elements load_view(const std::filesystem::path& root)
{
    xdraft::model::Elements elements;
    std::error_code error;

    if (!std::filesystem::is_directory(root, error)) return elements;

    // Symbolic links are not followed: a project never reads outside of its folder
    std::filesystem::recursive_directory_iterator it(root, error);
    for (; !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error)) {
        const std::filesystem::path& file = it->path();
        if (it->is_symlink(error) || !it->is_regular_file(error) || file.extension() != ".toml") continue;

        std::filesystem::path relative = file.lexically_relative(root);
        const bool module = relative.filename() == MODULE_FILE;
        relative = module ? relative.parent_path() : relative.replace_extension();
        const std::string id = relative.generic_string();
        if (!xdraft::model::valid_id(id)) fail(utils::exception::InternalCode::Parser, "invalid element name: " + file.string());

        x::app::Document document(file, x::app::Format::Toml);
        (void)document.load();
        if (!elements.emplace(id, xdraft::model::element_from(id, document.values())).second)
            fail(utils::exception::InternalCode::Parser, "'" + id + "' is both an element and a module");
        if (elements.size() > ELEMENT_LIMIT) fail(utils::exception::InternalCode::OutOfBounds, "too many elements in " + root.string());
    }
    if (error) fail(utils::exception::InternalCode::Read, root.string() + ": " + error.message());
    add_implicit_modules(elements);
    return elements;
}

static xdraft::model::Positions load_positions(const std::filesystem::path& file)
{
    xdraft::model::Positions positions;
    x::app::Document document(file, x::app::Format::Toml);

    if (!document.load()) return positions;

    const auto all = document.values().find("positions");
    if (all == document.values().end() || !all->is_object()) return positions;
    for (const auto &[id, value]: all->items())
        if (value.is_array() && value.size() == 2 && value[0].is_number() && value[1].is_number())
            positions[id] = {value[0].get<double>(), value[1].get<double>()};
    return positions;
}

// scan.json is written by the scan: a file that can't be read gives no cycle
static std::vector<std::vector<std::string>> load_cycles(const std::filesystem::path& folder)
{
    std::vector<std::vector<std::string>> cycles;
    const std::optional<std::string> content = x::app::read_file(folder / "scan.json");

    if (!content.has_value()) return cycles;

    const xdraft::model::Value value = xdraft::model::Value::parse(*content, nullptr, false);
    if (!value.is_object() || !value.contains("cycles") || !value.at("cycles").is_array()) return cycles;
    for (const xdraft::model::Value& cycle: value.at("cycles")) {
        std::vector<std::string> path;
        for (const xdraft::model::Value& file: cycle)
            if (file.is_string()) path.push_back(file.get<std::string>());
        if (!path.empty()) cycles.push_back(std::move(path));
    }
    return cycles;
}

xdraft::model::Project xdraft::model::load_project(const std::filesystem::path& folder)
{
    xdraft::model::Project project;
    x::app::Document document(folder / PROJECT_FILE, x::app::Format::Toml);

    if (!document.load()) fail(utils::exception::InternalCode::Read, "no project.toml in " + folder.string());
    project.folder = folder;
    project.config = xdraft::model::config_from(document.values(), (folder / PROJECT_FILE).string());
    project.design = load_view(folder / "design");
    project.map = load_view(folder / "map");
    project.cycles = load_cycles(folder);
    for (const char* view: {"design", "map"})
        project.layout[view] = load_positions(folder / "layout" / (std::string(view) + ".toml"));
    return project;
}

void xdraft::model::create_project(const std::filesystem::path& folder, const std::string& name, const std::vector<std::string>& packs)
{
    std::error_code error;

    if (std::filesystem::exists(folder / PROJECT_FILE, error))
        fail(utils::exception::InternalCode::InvalidAction, "a project already exists in " + folder.string());
    std::filesystem::create_directories(folder / "design", error);
    if (error) fail(utils::exception::InternalCode::Write, folder.string() + ": " + error.message());

    x::app::Document document(folder / PROJECT_FILE, x::app::Format::Toml);
    document.set("format", 1);
    document.set("name", name);
    document.set("packs", packs);
    document.set("mcp.level", "propose");
    document.save();
}

std::filesystem::path xdraft::model::find_project(const std::filesystem::path& start)
{
    std::error_code error;
    std::filesystem::path folder = std::filesystem::absolute(start, error).lexically_normal();

    while (true) {
        if (std::filesystem::exists(folder / PROJECT_FILE, error) && folder.extension() == ".xdraft") return folder;
        if (folder == start && std::filesystem::exists(folder / PROJECT_FILE, error)) return folder; // named otherwise

        std::vector<std::filesystem::path> found;
        for (std::filesystem::directory_iterator it(folder, error); !error && it != std::filesystem::directory_iterator(); it.increment(error))
            if (it->path().extension() == ".xdraft" && std::filesystem::exists(it->path() / PROJECT_FILE, error))
                found.push_back(it->path());
        error.clear();
        if (found.size() == 1) return found.front();
        if (found.size() > 1) fail(utils::exception::InternalCode::InvalidArgument, "several projects in " + folder.string() + ", name one with --project");
        if (!folder.has_relative_path()) break; // root reached
        folder = folder.parent_path();
    }
    if (std::filesystem::exists(start / PROJECT_FILE, error)) return std::filesystem::absolute(start, error);
    fail(utils::exception::InternalCode::Read, "no xdraft project found from " + start.string() + " (create one with `xdraft new`)");
}

std::string xdraft::model::signature(const std::filesystem::path& folder)
{
    std::vector<std::string> entries;
    std::error_code error;

    const auto add = [&entries](const std::filesystem::path& file) { // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        std::error_code failed;
        const std::uintmax_t size = std::filesystem::file_size(file, failed);
        if (failed) return;
        const std::filesystem::file_time_type::rep time = std::filesystem::last_write_time(file, failed).time_since_epoch().count();
        entries.push_back(std::format("{}|{}|{}", file.generic_string(), size, static_cast<long long>(time)));
    };

    add(folder / PROJECT_FILE);
    add(folder / "scan.json"); // include cycles of the last scan
    for (const char* sub: {"design", "map", "layout", "packs"}) {
        std::filesystem::recursive_directory_iterator it(folder / sub, error);
        for (; !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error))
            if (it->path().extension() == ".toml") add(it->path());
        error.clear();
    }
    std::ranges::sort(entries);

    std::string all;
    for (const std::string& entry: entries)
        all += entry + '\n';
    return all;
}

// The folders left empty by a removal, up to the view
static void prune(std::filesystem::path folder, const std::filesystem::path& root)
{
    std::error_code error;

    while (folder != root && folder.has_relative_path() && std::filesystem::is_empty(folder, error) && !error) {
        if (!std::filesystem::remove(folder, error)) return;
        folder = folder.parent_path();
    }
}

static void write_element(const std::filesystem::path& file, const xdraft::model::Element& element)
{
    x::app::Document document(file, x::app::Format::Toml);

    (void)document.load(); // the comments of the file are kept

    xdraft::model::Value& values = document.values();
    const xdraft::model::Value next = xdraft::model::to_value(element);
    for (const char* key: {"kind", "summary", "visibility", "tags", "fields", "members", "links", "source", "confidence"}) {
        if (next.contains(key)) values[key] = next[key];
        else values.erase(key);
    }
    document.save();
}

void xdraft::model::write_elements(const std::filesystem::path& folder, std::string_view view, const xdraft::model::Changeset& changes)
{
    const std::filesystem::path root = folder / view;
    std::error_code error;

    // Removals first: an element may become a module of the same id
    for (const auto &[id, change]: changes) {
        if (!change.before.has_value()) continue;
        xdraft::model::check_id(id);

        const std::filesystem::path file = element_file(root, *change.before);
        if (change.after.has_value() && element_file(root, *change.after) == file) continue;
        std::filesystem::remove(file, error);
        if (error) fail(utils::exception::InternalCode::Write, file.string() + ": " + error.message());
        prune(file.parent_path(), root);
    }
    for (const auto &[id, change]: changes) {
        if (!change.after.has_value()) continue;
        xdraft::model::check_id(id);
        write_element(element_file(root, *change.after), *change.after);
    }
}

void xdraft::model::write_positions(const std::filesystem::path& folder, std::string_view view, const xdraft::model::Positions& positions)
{
    x::app::Document document(folder / "layout" / (std::string(view) + ".toml"), x::app::Format::Toml);
    xdraft::model::Value all = xdraft::model::Value::object();

    (void)document.load();
    for (const auto &[id, position]: positions)
        all[id] = {position.x, position.y};
    document.values()["positions"] = all;
    document.save();
}

void xdraft::model::write_cycles(const std::filesystem::path& folder, const std::vector<std::vector<std::string>>& cycles)
{
    x::app::write_file(folder / "scan.json", xdraft::model::Value{{"cycles", cycles}}.dump(2) + "\n", x::app::Access::Shared);
}

void xdraft::model::write_setting(const std::filesystem::path& folder, std::string_view key, const xdraft::model::Value& value)
{
    x::app::Document document(folder / PROJECT_FILE, x::app::Format::Toml);

    if (!document.load()) fail(utils::exception::InternalCode::Read, "no project.toml in " + folder.string());
    document.set(key, value);
    document.save();
}
