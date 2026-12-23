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
##  @file model_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/declaration.hpp"
#include "xdraft/core/model/operations.hpp"
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/store.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include "xdraft/core/model/ids.hpp"
#include <x/app/paths/files.hpp>
#include <iterator>
#include <charconv>

static constexpr std::string_view AUTHOR = "cli";
static constexpr std::size_t APPLY_LIMIT = 4 * 1024 * 1024; // bytes of an operations file

[[noreturn]] static void refuse(const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, why);
}

static const xdraft::model::Elements& view_of(const xdraft::cli::Session& session, const xdraft::model::Workspace& workspace)
{
    return session.arguments.map ? workspace.project().map : workspace.project().design;
}

static const xdraft::model::Element& element_of(const xdraft::model::Elements& elements, const std::string& id)
{
    const auto it = elements.find(id);

    if (it == elements.end()) refuse("no element: " + id);
    return it->second;
}

// One edit of the design, what changed is written
static int edit(const xdraft::cli::Session& session, xdraft::model::Workspace& workspace, const xdraft::model::Value& ops)
{
    const std::string changes = xdraft::model::changes_text(workspace.edit(ops, AUTHOR));

    session.output << (changes.empty() ? "nothing changed\n" : changes);
    return 0;
}

int xdraft::cli::new_command(const xdraft::cli::Session& session)
{
    const xdraft::cli::Arguments& arguments = session.arguments;
    std::vector<std::string> packs;
    std::string name = arguments.name;
    std::string list = arguments.packs.empty() ? "object" : arguments.packs;

    xdraft::cli::expect_words(session, 0, 1, "new [folder] [--name N] [--packs a,b]");
    std::filesystem::path folder = arguments.targets.empty() ? session.current
        : (session.current / arguments.targets.front()).lexically_normal();
    if (!folder.has_filename()) folder = folder.parent_path();
    if (folder.extension() != ".xdraft") {
        if (name.empty()) name = folder.filename().string();
        folder /= name + ".xdraft";
    } else if (name.empty()) name = folder.stem().string();

    for (std::size_t start = 0; start <= list.size();) {
        const std::size_t end = std::min(list.find(',', start), list.size());
        if (end > start) packs.push_back(list.substr(start, end - start));
        start = end + 1;
    }
    xdraft::model::create_project(folder, name, packs);
    session.output << folder.string() << std::endl;
    return 0;
}

int xdraft::cli::tree_command(const xdraft::cli::Session& session)
{
    const xdraft::cli::Arguments& arguments = session.arguments;

    xdraft::cli::expect_words(session, 0, 1, "tree [module] [--depth N] [--map] [--json]");
    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::model::Elements& elements = view_of(session, workspace);
    const std::string module = arguments.targets.empty() ? "" : arguments.targets.front();

    if (!arguments.common.json) {
        session.output << xdraft::model::outline_text(elements, module, arguments.depth);
        return 0;
    }
    xdraft::model::Elements kept;
    for (const auto &[id, element]: elements)
        if (module.empty() || xdraft::model::is_under(id, module)) kept.emplace(id, element);
    xdraft::cli::print_value(session, xdraft::model::to_value(kept));
    return 0;
}

int xdraft::cli::show_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 1, 1, "show <id> [--map] [--json]");

    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::model::Elements& elements = view_of(session, workspace);
    const std::string& id = session.arguments.targets.front();

    if (!session.arguments.common.json) {
        session.output << xdraft::model::element_text(elements, id);
        return 0;
    }
    xdraft::model::Value value = xdraft::model::to_value(element_of(elements, id));
    value["id"] = id;
    xdraft::cli::print_value(session, value);
    return 0;
}

int xdraft::cli::search_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 1, 1, "search <text> [--kind K] [--map] [--json]");

    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::model::Elements& elements = view_of(session, workspace);
    const std::string found = xdraft::model::search_text(elements, session.arguments.targets.front(), session.arguments.kind);

    if (!session.arguments.common.json) {
        session.output << found;
        return 0;
    }
    xdraft::model::Value ids = xdraft::model::Value::array();
    for (std::size_t start = 0; start < found.size(); start = found.find('\n', start) + 1)
        ids.push_back(found.substr(start, found.find(':', start) - start)); // an id has no ':'
    xdraft::cli::print_value(session, ids);
    return 0;
}

int xdraft::cli::add_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 2, 2, "add <id> <kind> [--summary S]");

    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const std::string& kind = session.arguments.targets.at(1);

    if (xdraft::cli::packs_of(workspace, session.errors).type(kind) == nullptr)
        session.errors << "warning: no pack of the project declares the kind '" << kind << "'" << std::endl;
    return edit(session, workspace, {{"op", "add"}, {"id", session.arguments.targets.front()}, {"kind", kind},
        {"summary", session.arguments.summary}});
}

// The value of a field, of the type its pack gives it
static xdraft::model::Value field_value(const xdraft::pack::NodeType* type, const std::string& name, const std::string& text)
{
    std::int64_t number = 0;

    if (text.empty()) return nullptr; // removed
    if (type == nullptr) return text;
    for (const xdraft::pack::FieldDef& field: type->fields) {
        if (field.name != name) continue;
        if (field.type == "bool") {
            if (text != "true" && text != "false") refuse("field." + name + " is true or false");
            return text == "true";
        }
        if (field.type == "int") {
            const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), number);
            if (result.ec != std::errc() || result.ptr != text.data() + text.size()) refuse("field." + name + " is a whole number");
            return number;
        }
    }
    return text;
}

int xdraft::cli::set_command(const xdraft::cli::Session& session)
{
    const std::vector<std::string>& targets = session.arguments.targets;
    static constexpr std::string_view USAGE = "set <id> <key>=<value>... (summary, visibility, tags, kind, field.<name>)";

    xdraft::cli::expect_words(session, 2, 64, USAGE);
    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::model::Element& element = element_of(workspace.project().design, targets.front());
    const xdraft::pack::PackSet packs = xdraft::cli::packs_of(workspace, session.errors);
    const xdraft::pack::NodeType* type = packs.type(element.kind);
    xdraft::model::Value op = {{"op", "set"}, {"id", element.id}};

    for (std::size_t i = 1; i < targets.size(); ++i) {
        const std::size_t equal = targets[i].find('=');
        if (equal == std::string::npos) refuse("usage: xdraft " + std::string(USAGE));
        const std::string key = targets[i].substr(0, equal);
        const std::string value = targets[i].substr(equal + 1);
        if (key == "summary" || key == "visibility" || key == "kind") op[key] = value;
        else if (key == "tags") {
            op["tags"] = xdraft::model::Value::array();
            for (std::size_t start = 0; start <= value.size();) {
                const std::size_t end = std::min(value.find(',', start), value.size());
                if (end > start) op["tags"].push_back(value.substr(start, end - start));
                start = end + 1;
            }
        } else if (key.starts_with("field.") && key.size() > 6)
            op["fields"][key.substr(6)] = field_value(type, key.substr(6), value);
        else refuse("unknown key: " + key);
    }
    return edit(session, workspace, op);
}

int xdraft::cli::member_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 2, 2, "member <id> <declaration> [--kind K] [--summary S] [--delete]");

    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const std::string& id = session.arguments.targets.front();

    if (session.arguments.deletion)
        return edit(session, workspace, xdraft::model::member_removal(id, session.arguments.targets.at(1)));
    xdraft::model::Member member = xdraft::model::parse_member(session.arguments.targets.at(1));
    if (!session.arguments.kind.empty()) member.kind = session.arguments.kind;
    if (!session.arguments.summary.empty()) member.summary = session.arguments.summary;
    return edit(session, workspace, {{"op", "member_put"}, {"id", id}, {"member", xdraft::model::to_value(member)}});
}

int xdraft::cli::link_command(const xdraft::cli::Session& session)
{
    const std::vector<std::string>& targets = session.arguments.targets;
    const std::string& command = session.arguments.command;

    xdraft::cli::expect_words(session, 3, 3, command + " <from> <kind> <to>");
    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);

    if (command == "link" && xdraft::cli::packs_of(workspace, session.errors).link(targets.at(1)) == nullptr)
        session.errors << "warning: no pack of the project declares the link '" << targets.at(1) << "'" << std::endl;
    xdraft::model::Value op = {{"op", command}, {"id", targets.at(0)}, {"kind", targets.at(1)}, {"to", targets.at(2)}};
    if (command == "link") op["label"] = session.arguments.label;
    return edit(session, workspace, op);
}

int xdraft::cli::rename_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 2, 2, "rename <id> <new id>");

    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    return edit(session, workspace, {{"op", "rename"}, {"id", session.arguments.targets.front()},
        {"to", session.arguments.targets.at(1)}});
}

int xdraft::cli::remove_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 1, 1, "remove <id> [--yes]");

    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::model::Value op = {{"op", "remove"}, {"id", session.arguments.targets.front()}};

    // There is no undo from one command to the next: what goes is shown first
    session.errors << xdraft::model::changes_text(workspace.preview(op));
    if (!xdraft::cli::confirmed(session, "Remove?")) {
        session.errors << "nothing removed" << std::endl;
        return 1;
    }
    return edit(session, workspace, op);
}

int xdraft::cli::apply_command(const xdraft::cli::Session& session)
{
    std::string text;

    xdraft::cli::expect_words(session, 1, 1, "apply <file|->");
    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const std::string& source = session.arguments.targets.front();

    if (source == "-") {
        text.assign(std::istreambuf_iterator<char>(session.input), std::istreambuf_iterator<char>());
    } else {
        const std::optional<std::string> read = x::app::read_file(session.current / source, APPLY_LIMIT);
        if (!read) refuse("no such file: " + source);
        text = *read;
    }

    const xdraft::model::Value ops = xdraft::model::Value::parse(text, nullptr, false);
    if (ops.is_discarded())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "not valid JSON: " + source);
    return edit(session, workspace, ops);
}
