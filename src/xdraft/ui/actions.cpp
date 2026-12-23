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
##  @file actions.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/actions.hpp"
#include <x/design/shortcuts.hpp>
#include <x/design/Texts.hpp>
#include <x/app/text.hpp>
#include <algorithm>
#include <array>

static constexpr std::array<std::string_view, 8> SHARED = {"new", "search", "refresh", "tab-next", "tab-previous", "theme", "help", "quit"};

const std::vector<xdraft::ui::Action>& xdraft::ui::own_actions(void)
{
    static const std::vector<xdraft::ui::Action> actions = {
        {"summary",    "Ctrl+E",       "Ctrl+E",   "e",          "Edit the summary"},
        {"member",     "Ctrl+M",       "Ctrl+M",   "m",          "Add or change a member"},
        {"member-del", "Ctrl+Shift+M", "Alt+M",    "M",          "Remove a member"},
        {"link",       "Ctrl+L",       "Ctrl+L",   "l",          "Add a link"},
        {"unlink",     "Ctrl+Shift+L", "Alt+L",    "L",          "Remove a link"},
        {"rename",     "F2",           "F2",       "f2",         "Rename or move"},
        {"delete",     "Delete",       "Delete",   "delete; d",  "Remove"},
        {"undo",       "Ctrl+Z",       "Ctrl+Z",   "u",          "Undo"},
        {"redo",       "Ctrl+Y",       "Ctrl+Y",   "ctrl+r; U",  "Redo"},
        {"check",      "F7",           "Alt+C",    "c",          "Run the checks"},
        {"view",       "F4",           "Alt+V",    "v",          "Design or map"},
        {"proposals",  "F6",           "Alt+R",    "p",          "Proposals waiting"},
        {"accept",     "Ctrl+Return",  "Ctrl+Enter", "a",        "Accept"},
        {"reject",     "Ctrl+Delete",  "Alt+X",    "x",          "Reject"},
        {"gaps",       "F8",           "Alt+G",    "g",          "Gaps between design and code"},
        {"scan",       "F9",           "Alt+S",    "s",          "Scan the linked code"},
        {"export",     "Ctrl+Shift+E", "Alt+E",    "",           "Export"},
        {"generate",   "Ctrl+Shift+G", "",         "",           "Generate skeleton files"},
        {"open",       "Ctrl+O",       "",         "",           "Open a project"},
        {"project",    "Ctrl+Shift+N", "",         "",           "New project"},
    };

    return actions;
}

// A shared key name as x::term writes it: "Ctrl+PgDown" -> "ctrl+pagedown"
static std::string terminal_key(std::string_view name)
{
    std::string key = x::app::lower(name);
    const std::size_t page = key.find("pg");

    if (page != std::string::npos) key.replace(page, 2, "page");
    return key;
}

std::vector<std::string> xdraft::ui::keys_of(std::string_view id, const xdraft::ui::Front front)
{
    const std::vector<xdraft::ui::Action>& own = xdraft::ui::own_actions();
    const auto it = std::ranges::find(own, id, &xdraft::ui::Action::id);
    const x::design::Shortcut* shared = x::design::find_shortcut(id);
    std::string_view keys;
    std::vector<std::string> list;

    if (it != own.end()) keys = front == xdraft::ui::Front::Gui ? it->keys : front == xdraft::ui::Front::Web ? it->web : it->tty;
    else if (shared != nullptr) keys = front == xdraft::ui::Front::Gui ? shared->keys : front == xdraft::ui::Front::Web ? shared->web : shared->tty;
    for (const std::string_view key: x::design::split_keys(keys)) {
        if (it == own.end() && front == xdraft::ui::Front::Tty) list.push_back(terminal_key(key));
        else list.emplace_back(key);
    }
    return list;
}

std::string xdraft::ui::label_of(std::string_view id)
{
    const std::vector<xdraft::ui::Action>& own = xdraft::ui::own_actions();
    const auto it = std::ranges::find(own, id, &xdraft::ui::Action::id);
    const x::design::Shortcut* shared = x::design::find_shortcut(id);

    if (it != own.end()) return std::string(it->label);
    if (shared == nullptr) return std::string(id);
    return x::design::Texts().get(shared->text);
}

std::vector<std::string_view> xdraft::ui::action_ids(void)
{
    std::vector<std::string_view> ids(SHARED.begin(), SHARED.end());

    for (const xdraft::ui::Action& action: xdraft::ui::own_actions())
        ids.push_back(action.id);
    return ids;
}
