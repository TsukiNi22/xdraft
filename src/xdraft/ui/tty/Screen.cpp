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
##  @file Screen.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/check/checks.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/ui/tty/Screen.hpp"
#include "xdraft/ui/actions.hpp"
#include <x/app/text.hpp>
#include <algorithm>

static constexpr int TABS = 4;

bool xdraft::tty::is_action(const x::term::Event& event, std::string_view id)
{
    return std::ranges::any_of(xdraft::ui::keys_of(id, xdraft::ui::Front::Tty),
        [&event](const std::string& key) {return x::term::is_key(event, key);});
}

xdraft::tty::Screen::Screen(xdraft::model::Workspace& workspace, std::filesystem::path trustFile,
    const x::term::Capabilities& capabilities)
: _workspace{workspace}, _trustFile{std::move(trustFile)},
_packs{workspace.project().config.packs, xdraft::pack::project_folders(workspace.folder())},
_capabilities{capabilities}, _theme{x::term::fit_theme(x::term::dark_theme(), capabilities)}
{
    this->reload_();
    if (!this->_packs.problems().empty()) this->note_(this->_packs.problems().front(), x::term::Tone::Warn);
}

void xdraft::tty::Screen::select_(std::string_view id)
{
    const auto it = std::ranges::find(this->_ids, id);

    if (it != this->_ids.end()) this->_tree.select(static_cast<std::size_t>(it - this->_ids.begin()));
    this->_scroll = 0;
}

void xdraft::tty::Screen::note_(std::string text, const x::term::Tone tone)
{
    this->_message = std::move(text);
    this->_tone = tone;
}

// Everything shown is computed again, the selected element stays selected
void xdraft::tty::Screen::reload_(void)
{
    const std::string selected = this->selected_();
    const std::string wanted = x::app::lower(this->_filter);

    this->_ids.clear();
    for (const auto &[id, _]: this->view_())
        if (wanted.empty() || x::app::lower(id).find(wanted) != std::string::npos) this->_ids.push_back(id);
    std::ranges::sort(this->_ids, xdraft::model::id_before);
    this->_tree.resize(this->_ids.size());
    if (!selected.empty()) this->select_(selected);

    this->_findings = xdraft::check::run_checks(this->_workspace.project(), this->_packs,
        {.view = this->_map ? "map" : "design", .trustFile = this->_trustFile, .scripts = false});
    this->_checks.resize(this->_findings.size());
    this->_proposals = xdraft::model::list_proposals(this->_workspace.folder());
    this->_waiting.resize(this->_proposals.size());
    this->_gaps = xdraft::scan::gaps_of(this->_workspace.project(), this->_packs);
    this->_differences.resize(this->_gaps.size());
}

bool xdraft::tty::Screen::refresh(void)
{
    const std::size_t waiting = this->_proposals.size();
    bool changed = false;

    this->guarded_([this, waiting, &changed]() {
        changed = this->_workspace.refresh()
            || xdraft::model::list_proposals(this->_workspace.folder()).size() != waiting;
        if (changed) this->reload_();
    });
    return changed;
}

void xdraft::tty::Screen::guarded_(const std::function<void(void)>& run)
{
    try {
        run();
    } catch (const utils::exception::IException& e) {
        this->note_(e.info(), x::term::Tone::Danger);
    } catch (const std::exception& e) {
        this->note_(e.what(), x::term::Tone::Danger);
    }
}

void xdraft::tty::Screen::help_(void)
{
    std::vector<std::string> lines;

    for (const std::string_view id: xdraft::ui::action_ids()) {
        std::string keys;
        for (const std::string& key: xdraft::ui::keys_of(id, xdraft::ui::Front::Tty))
            keys += (keys.empty() ? "" : ", ") + key;
        if (keys.empty()) continue; // an action of the graphical editors alone
        keys.resize(std::max<std::size_t>(keys.size() + 1, 14), ' ');
        lines.push_back(keys + xdraft::ui::label_of(id));
    }
    lines.push_back("1 2 3 4       Design, checks, proposals, gaps");
    lines.push_back("J K           Scroll the details");
    this->_dialog = x::term::Dialog::text("Keys", std::move(lines));
}

bool xdraft::tty::Screen::common_(const x::term::Event& event)
{
    if (is_action(event, "quit")) this->_done = true;
    else if (is_action(event, "help")) this->help_();
    else if (x::term::is_key(event, "1")) this->_tab = xdraft::tty::Tab::Tree;
    else if (is_action(event, "check") || x::term::is_key(event, "2")) this->_tab = xdraft::tty::Tab::Checks;
    else if (is_action(event, "proposals") || x::term::is_key(event, "3")) this->_tab = xdraft::tty::Tab::Proposals;
    else if (is_action(event, "gaps") || x::term::is_key(event, "4")) this->_tab = xdraft::tty::Tab::Gaps;
    else if (is_action(event, "scan")) this->scan_();
    else if (is_action(event, "tab-next") || x::term::is_key(event, "tab"))
        this->_tab = static_cast<xdraft::tty::Tab>((static_cast<int>(this->_tab) + 1) % TABS);
    else if (is_action(event, "tab-previous") || x::term::is_key(event, "shift+tab"))
        this->_tab = static_cast<xdraft::tty::Tab>((static_cast<int>(this->_tab) + TABS - 1) % TABS);
    else if (is_action(event, "view")) {
        this->_map = !this->_map;
        this->reload_();
    } else if (is_action(event, "theme")) {
        this->_light = !this->_light;
        this->_theme = x::term::fit_theme(this->_light ? x::term::light_theme() : x::term::dark_theme(), this->_capabilities);
    } else if (is_action(event, "refresh")) {
        (void)this->_workspace.refresh();
        this->reload_();
        this->note_("read again", x::term::Tone::Muted);
    } else if (is_action(event, "cancel")) {
        this->_tab = xdraft::tty::Tab::Tree;
        this->_filter.clear();
        this->_message.clear();
        this->reload_();
    } else return false;
    return true;
}

void xdraft::tty::Screen::handle(const x::term::Event& event)
{
    if (this->_dialog) {
        const x::term::Answer answer = this->_dialog->handle(event);
        if (answer == x::term::Answer::Open) return;
        const std::string typed = this->_dialog->value();
        // Taken out first: what it runs may open the next dialog
        const std::function<void(const std::string&)> run = std::move(this->_accepted);
        this->_dialog.reset();
        this->_accepted = nullptr;
        if (answer == x::term::Answer::Accepted && run) this->guarded_([&run, &typed]() {run(typed);});
        return;
    }
    if (this->_hits.handle(event)) return;
    this->guarded_([this, &event]() {
        if (this->common_(event)) return;
        switch (this->_tab) {
            case xdraft::tty::Tab::Tree:      this->treeEvent_(event);      break;
            case xdraft::tty::Tab::Checks:    this->checksEvent_(event);    break;
            case xdraft::tty::Tab::Proposals: this->proposalsEvent_(event); break;
            case xdraft::tty::Tab::Gaps:      this->gapsEvent_(event);      break;
        }
    });
}

void xdraft::tty::Screen::treeEvent_(const x::term::Event& event)
{
    if (this->_tree.handle(event)) {
        this->_scroll = 0;
    } else if (x::term::is_key(event, "J")) {
        ++this->_scroll;
    } else if (x::term::is_key(event, "K")) {
        this->_scroll = std::max(this->_scroll - 1, 0);
    } else if (is_action(event, "search")) {
        this->ask_("Show the ids that hold", this->_filter, [this](const std::string& text) {
            this->_filter = text;
            this->reload_();
        });
    } else this->editEvent_(event);
}

void xdraft::tty::Screen::checksEvent_(const x::term::Event& event)
{
    if (this->_checks.handle(event)) return;
    if (!x::term::is_key(event, "enter") || this->_checks.selected() >= this->_findings.size()) return;

    const std::string element = this->_findings[this->_checks.selected()].element;
    if (element.empty()) return;
    this->_tab = xdraft::tty::Tab::Tree;
    this->_filter.clear();
    this->reload_();
    this->select_(element);
}

void xdraft::tty::Screen::proposalsEvent_(const x::term::Event& event)
{
    if (this->_waiting.handle(event) || this->_waiting.selected() >= this->_proposals.size()) return;

    const xdraft::model::Proposal proposal = this->_proposals[this->_waiting.selected()];
    if (x::term::is_key(event, "enter")) {
        std::vector<std::string> lines = {proposal.summary, ""};
        const std::string changes = xdraft::model::changes_text(this->_workspace.preview(proposal.ops));
        for (std::size_t start = 0; start < changes.size(); start = changes.find('\n', start) + 1)
            lines.push_back(changes.substr(start, changes.find('\n', start) - start));
        this->_dialog = x::term::Dialog::text("Proposal " + proposal.id, std::move(lines));
    } else if (is_action(event, "accept")) {
        (void)xdraft::model::accept_proposal(this->_workspace, proposal.id, "tty");
        this->reload_();
        this->note_("accepted: " + proposal.summary + " (u undoes)", x::term::Tone::Ok);
    } else if (is_action(event, "reject")) {
        this->confirm_("Reject this proposal?", {proposal.summary, "It is deleted."}, [this, id = proposal.id]() {
            xdraft::model::reject_proposal(this->_workspace.folder(), id);
            this->reload_();
            this->note_("rejected", x::term::Tone::Muted);
        });
    }
}
