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
##  @file edits.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/declaration.hpp"
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/ui/tty/Screen.hpp"
#include "xdraft/ui/actions.hpp"
#include <algorithm>
#include <array>

static constexpr std::string_view AUTHOR = "tty";
static constexpr std::size_t FIELD_LIMIT = 4096; // characters the field of x::term keeps, the rest is dropped
static constexpr std::array<std::string_view, 9> EDITS = {
    "new", "summary", "member", "member-del", "link", "unlink", "rename", "delete", "redo",
};

[[noreturn]] static void refuse(const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, why);
}

// "word rest of the line" -> <word, rest>
static std::pair<std::string, std::string> two_words(const std::string& text, const std::string& usage)
{
    const std::size_t space = text.find(' ');
    const std::size_t rest = text.find_first_not_of(' ', space);

    if (space == std::string::npos || space == 0 || rest == std::string::npos) refuse("expected: " + usage);
    return {text.substr(0, space), text.substr(rest, text.find_last_not_of(' ') + 1 - rest)};
}

static std::size_t characters_of(const std::string& text)
{
    // A UTF-8 character has one byte that is not a continuation one
    return static_cast<std::size_t>(std::ranges::count_if(text, [](const char c) {return (static_cast<unsigned char>(c) & 0xC0) != 0x80;}));
}

static std::string action_of(const x::term::Event& event)
{
    for (const std::string_view id: EDITS)
        for (const std::string& key: xdraft::ui::keys_of(id, xdraft::ui::Front::Tty))
            if (x::term::is_key(event, key)) return std::string(id);
    for (const std::string& key: xdraft::ui::keys_of("undo", xdraft::ui::Front::Tty))
        if (x::term::is_key(event, key)) return "undo";
    return "";
}

void xdraft::tty::Screen::ask_(std::string title, std::string_view initial, std::function<void(const std::string&)> run)
{
    this->_asked = title;
    this->_dialog = x::term::Dialog::input(std::move(title), initial);
    this->_accepted = std::move(run);
}

void xdraft::tty::Screen::answer_(const x::term::Event& event)
{
    const x::term::Answer answer = this->_dialog->handle(event);

    if (answer == x::term::Answer::Open) return;
    const std::string typed = this->_dialog->value();
    const std::string asked = std::move(this->_asked);
    // Taken out first: what it runs may open the next dialog
    const std::function<void(const std::string&)> run = std::move(this->_accepted);
    this->_dialog.reset();
    this->_accepted = nullptr;
    this->_asked.clear();
    if (answer != x::term::Answer::Accepted || !run) return;

    // A full field may have dropped the end of a paste: nothing is applied
    if (!asked.empty() && characters_of(typed) >= FIELD_LIMIT) {
        this->note_("the text is too long for this field: nothing was changed", x::term::Tone::Danger);
        this->ask_(asked, typed, run);
    } else if (!this->guarded_([&run, &typed]() {run(typed);}) && !asked.empty() && !this->_dialog) {
        this->ask_(asked, typed, run); // what was typed is kept, to correct it
    }
}

void xdraft::tty::Screen::confirm_(std::string title, std::vector<std::string> lines, std::function<void(void)> run)
{
    this->_asked.clear();
    this->_dialog = x::term::Dialog::confirm(std::move(title), std::move(lines));
    this->_accepted = [run = std::move(run)](const std::string&) {run();};
}

void xdraft::tty::Screen::edit_(const xdraft::model::Value& ops)
{
    const std::string changes = xdraft::model::changes_text(this->_workspace.edit(ops, AUTHOR));
    const std::ptrdiff_t count = std::ranges::count(changes, '\n');

    this->reload_();
    this->note_(count == 0 ? "nothing changed" : std::to_string(count) + " changed (u undoes)",
        count == 0 ? x::term::Tone::Muted : x::term::Tone::Ok);
}

void xdraft::tty::Screen::editEvent_(const x::term::Event& event)
{
    const std::string action = action_of(event);
    const std::string id = this->selected_();

    if (action.empty()) return;
    if (this->_map) {
        this->note_("the map is what the code says: edit the design (v)", x::term::Tone::Warn);
        return;
    }
    if (action == "undo" || action == "redo") {
        const bool done = action == "undo" ? this->_workspace.undo(AUTHOR) : this->_workspace.redo(AUTHOR);
        this->reload_();
        this->note_(done ? action + " done" : "nothing to " + action, x::term::Tone::Muted);
        return;
    }
    if (action == "new") {
        const auto it = this->view_().find(id);
        std::string prefix = it != this->view_().end() && it->second.kind == xdraft::model::MODULE_KIND
            ? id : xdraft::model::module_of(id);
        if (!prefix.empty()) prefix += "/";
        this->ask_("New element: <id> <kind>", prefix, [this](const std::string& text) {
            const auto [created, kind] = two_words(text, "<id> <kind>");
            this->edit_({{"op", "add"}, {"id", created}, {"kind", kind}, {"summary", ""}});
            if (this->_packs.type(kind) == nullptr) this->note_("no pack declares the kind '" + kind + "'", x::term::Tone::Warn);
            this->select_(created);
        });
        return;
    }
    if (id.empty()) return; // every other action is about an element

    if (action == "summary") {
        const std::string& summary = this->view_().at(id).summary;
        // The field is one line of a limited length: it would write back less than it was given
        if (summary.find('\n') != std::string::npos || characters_of(summary) >= FIELD_LIMIT) {
            this->note_("too long for this field: edit it in the window or the web page", x::term::Tone::Warn);
            return;
        }
        this->ask_("Summary of " + id, summary, [this, id](const std::string& text) {
            this->edit_({{"op", "set"}, {"id", id}, {"summary", text}});
        });
    } else if (action == "member") {
        this->ask_("Member: + name(arg: Type): Type - summary", "+ ", [this, id](const std::string& text) {
            const xdraft::model::Member member = xdraft::model::parse_member(text);
            this->edit_({{"op", "member_put"}, {"id", id}, {"member", xdraft::model::to_value(member)}});
        });
    } else if (action == "member-del") {
        this->ask_("Remove the member: name or name(arg: Type)", "", [this, id](const std::string& text) {
            this->edit_(xdraft::model::member_removal(id, text));
        });
    } else if (action == "link" || action == "unlink") {
        this->ask_(action + " from " + id + ": <kind> <id>", "", [this, id, action](const std::string& text) {
            const auto [kind, to] = two_words(text, "<kind> <id>");
            this->edit_({{"op", action}, {"id", id}, {"kind", kind}, {"to", to}});
        });
    } else if (action == "rename") {
        this->ask_("New id of " + id, id, [this, id](const std::string& text) {
            this->edit_({{"op", "rename"}, {"id", id}, {"to", text}});
            this->select_(text);
        });
    } else if (action == "delete") {
        const xdraft::model::Value op = {{"op", "remove"}, {"id", id}};
        const std::string changes = xdraft::model::changes_text(this->_workspace.preview(op));
        std::vector<std::string> lines;
        for (std::size_t start = 0; start < changes.size(); start = changes.find('\n', start) + 1)
            lines.push_back(changes.substr(start, changes.find('\n', start) - start));
        this->confirm_("Remove " + id + "?", std::move(lines), [this, op]() {this->edit_(op);});
    }
}
