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
##  @file Workspace.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/operations.hpp"
#include "xdraft/core/model/Workspace.hpp"
#include "xdraft/core/model/store.hpp"
#include "xdraft/core/model/ids.hpp"
#include <x/app/service/InstanceLock.hpp>
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/app/log/AuditLog.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/paths/Paths.hpp>
#include <functional>
#include <algorithm>
#include <chrono>
#include <thread>

static constexpr std::size_t UNDO_LIMIT = 200;
static constexpr int LOCK_TRIES = 100;
static constexpr std::chrono::milliseconds LOCK_WAIT{20};

// One writer at a time on a project, whatever its process
class ProjectLock {
    private:
        x::app::InstanceLock _lock;
    public:
        ProjectLock(const std::filesystem::path& runtime, const std::filesystem::path& folder);
};

static std::filesystem::path lock_file(const std::filesystem::path& runtime, const std::filesystem::path& folder)
{
    const std::string key = x::security::to_hex(x::security::sha256(std::filesystem::weakly_canonical(folder).generic_string())).substr(0, 16);

    x::app::make_private_folder(runtime);
    return runtime / (key + ".lock");
}

ProjectLock::ProjectLock(const std::filesystem::path& runtime, const std::filesystem::path& folder)
: _lock{lock_file(runtime, folder)}
{
    for (int i = 0; i < LOCK_TRIES; ++i) {
        if (this->_lock.tryLock()) return;
        std::this_thread::sleep_for(LOCK_WAIT);
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
        "the project is being written by another process: " + folder.string());
}

xdraft::model::Workspace::Workspace(std::filesystem::path folder, std::filesystem::path runtime)
: _folder{std::move(folder)}, _runtime{std::move(runtime)}
{
    if (this->_runtime.empty()) this->_runtime = x::app::Paths("xdraft").runtime();
    this->_signature = xdraft::model::signature(this->_folder);
    this->_project = xdraft::model::load_project(this->_folder);
}

bool xdraft::model::Workspace::refresh(void)
{
    const std::string now = xdraft::model::signature(this->_folder);

    if (now == this->_signature) return false;
    this->_project = xdraft::model::load_project(this->_folder);
    this->_signature = now;
    return true;
}

void xdraft::model::Workspace::commit_(const xdraft::model::Changeset& changes, std::string_view author, std::string_view action)
{
    xdraft::model::Value ids = xdraft::model::Value::array();

    if (changes.empty()) return;
    xdraft::model::write_elements(this->_folder, "design", changes);
    this->_signature = xdraft::model::signature(this->_folder);
    for (const auto &[id, change]: changes)
        ids.push_back(id);
    x::app::AuditLog(this->_folder / "history", "edits").write(x::app::Level::Info, "model", author, action, {{"elements", ids}});
}

// The places of a renamed element, and of what it holds, follow it
static void follow_renames(const xdraft::model::Value& ops, const xdraft::model::Positions& layout, xdraft::model::Step& step)
{
    xdraft::model::Positions now = layout;

    for (const xdraft::model::Value& op: ops.is_array() ? ops: xdraft::model::Value::array({ops})) {
        if (op.value("op", "") != "rename") continue;

        const std::string from = op.value("id", "");
        const std::string to = op.value("to", "");
        xdraft::model::Positions next;
        for (const auto &[id, position]: now) {
            if (!xdraft::model::is_under(id, from) || from == to) {next.insert_or_assign(id, position); continue;}
            const std::string name = to + id.substr(from.size());
            next.insert_or_assign(name, position);
            step.before.insert_or_assign(id, position);
            step.after.insert_or_assign(name, position);
        }
        now = std::move(next);
    }
}

xdraft::model::Changeset xdraft::model::Workspace::edit(const xdraft::model::Value& ops, std::string_view author,
    const xdraft::model::Positions& placed)
{
    const ProjectLock lock(this->_runtime, this->_folder);

    (void)this->refresh();

    xdraft::model::Elements design = this->_project.design;
    xdraft::model::Step step;

    step.changes = xdraft::model::apply_operations(design, ops);
    this->commit_(step.changes, author, "edit");
    this->_project.design = std::move(design);
    if (step.changes.empty()) return step.changes;

    const xdraft::model::Positions& layout = this->_project.layout["design"];
    follow_renames(ops, layout, step);
    for (const auto &[id, position]: placed) {
        const auto old = layout.find(id);
        if (old != layout.end()) step.before.insert_or_assign(id, old->second);
        step.after.insert_or_assign(id, position);
    }
    if (!step.before.empty() || !step.after.empty()) {
        step.view = "design";
        this->place_(step.view, step.before, step.after);
    }

    const xdraft::model::Changeset changes = step.changes;
    this->push_(std::move(step));
    return changes;
}

xdraft::model::Changeset xdraft::model::Workspace::preview(const xdraft::model::Value& ops)
{
    (void)this->refresh();

    xdraft::model::Elements design = this->_project.design;
    return xdraft::model::apply_operations(design, ops);
}

xdraft::model::Changeset xdraft::model::Workspace::replaceDesign(const xdraft::model::Elements& design, std::string_view author)
{
    const ProjectLock lock(this->_runtime, this->_folder);

    (void)this->refresh();

    const xdraft::model::Changeset changes = xdraft::model::changes_between(this->_project.design, design);
    this->commit_(changes, author, "restore");
    this->_project.design = design;
    if (!changes.empty()) this->push_({.changes = changes, .view = {}, .before = {}, .after = {}});
    return changes;
}

xdraft::model::Changeset xdraft::model::Workspace::replaceMap(const xdraft::model::Elements& map, std::string_view author)
{
    const ProjectLock lock(this->_runtime, this->_folder);

    (void)this->refresh();

    const xdraft::model::Changeset changes = xdraft::model::changes_between(this->_project.map, map);
    if (changes.empty()) return changes;
    xdraft::model::write_elements(this->_folder, "map", changes);
    this->_signature = xdraft::model::signature(this->_folder);
    this->_project.map = map;
    x::app::AuditLog(this->_folder / "history", "edits").write(x::app::Level::Info, "map", author, "scan", {{"changed", changes.size()}});
    return changes;
}

// Places of `taken` are forgotten, those of `given` are written
void xdraft::model::Workspace::place_(std::string_view view, const xdraft::model::Positions& taken, const xdraft::model::Positions& given)
{
    xdraft::model::Positions& all = this->_project.layout[std::string(view)];

    for (const auto &[id, position]: taken)
        all.erase(id);
    for (const auto &[id, position]: given)
        all.insert_or_assign(id, position);
    xdraft::model::write_positions(this->_folder, view, all);
    this->_signature = xdraft::model::signature(this->_folder);
}

void xdraft::model::Workspace::push_(xdraft::model::Step step)
{
    this->_undo.push_back(std::move(step));
    if (this->_undo.size() > UNDO_LIMIT) this->_undo.erase(this->_undo.begin());
    this->_redo.clear();
}

bool xdraft::model::Workspace::step_(std::vector<xdraft::model::Step>& from, std::vector<xdraft::model::Step>& to,
    const bool reverse, std::string_view author)
{
    if (from.empty()) return false;

    const ProjectLock lock(this->_runtime, this->_folder);
    (void)this->refresh();

    xdraft::model::Elements design = this->_project.design;
    xdraft::model::Step step = from.back();
    xdraft::model::apply_changeset(design, step.changes, reverse);

    xdraft::model::Changeset written;
    for (const auto &[id, change]: step.changes)
        written[id] = reverse ? xdraft::model::Change{change.after, change.before} : change;
    this->commit_(written, author, reverse ? "undo" : "redo");
    this->_project.design = std::move(design);
    if (!step.view.empty()) this->place_(step.view, reverse ? step.after : step.before, reverse ? step.before : step.after);
    to.push_back(std::move(step));
    from.pop_back();
    return true;
}

bool xdraft::model::Workspace::movesOnly(const bool redo) const
{
    const std::vector<xdraft::model::Step>& steps = redo ? this->_redo : this->_undo;

    return !steps.empty() && steps.back().changes.empty();
}

void xdraft::model::Workspace::setPositions(std::string_view view, const xdraft::model::Positions& positions)
{
    if (view != "design" && view != "map")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown view: " + std::string(view));

    const ProjectLock lock(this->_runtime, this->_folder);
    (void)this->refresh();

    xdraft::model::Step step{.changes = {}, .view = std::string(view), .before = {}, .after = positions};
    const xdraft::model::Positions& all = this->_project.layout[step.view];

    if (positions.empty()) return;
    for (const auto &[id, position]: positions) {
        const auto old = all.find(id);
        if (old != all.end()) step.before.insert_or_assign(id, old->second);
    }
    this->place_(step.view, step.before, step.after);
    this->push_(std::move(step));
}

void xdraft::model::Workspace::setSetting(std::string_view key, const xdraft::model::Value& value)
{
    const ProjectLock lock(this->_runtime, this->_folder);

    xdraft::model::write_setting(this->_folder, key, value);
    this->_signature.clear();
    (void)this->refresh();
}

std::vector<xdraft::model::Value> xdraft::model::Workspace::history(const std::size_t count) const
{
    std::vector<std::filesystem::path> files;
    std::vector<xdraft::model::Value> entries;
    std::error_code error;

    for (std::filesystem::directory_iterator it(this->_folder / "history", error); !error && it != std::filesystem::directory_iterator(); it.increment(error))
        if (it->path().extension() == ".jsonl") files.push_back(it->path());
    std::ranges::sort(files, std::greater<>()); // newest day first: the date is in the name
    for (const std::filesystem::path& file: files) {
        const std::string text = x::app::read_file(file).value_or("");
        std::vector<xdraft::model::Value> day;
        std::size_t start = 0;
        while (start < text.size()) {
            const std::size_t end = text.find('\n', start);
            xdraft::model::Value entry = xdraft::model::Value::parse(text.substr(start, end - start), nullptr, false);
            if (entry.is_object()) day.push_back(std::move(entry));
            if (end == std::string::npos) break;
            start = end + 1;
        }
        entries.insert(entries.begin(), day.begin(), day.end());
        if (entries.size() >= count) break;
    }
    if (entries.size() > count) entries.erase(entries.begin(), entries.end() - static_cast<std::ptrdiff_t>(count));
    return entries;
}
