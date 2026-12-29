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
##  @file page_actions.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/declaration.hpp"
#include "xdraft/core/model/outline.hpp"
#include "xdraft/ui/gui/ProjectPage.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/ui/gui/dialogs.hpp"
#include <x/ui/widgets/controls.hpp>
#include <QApplication>
#include <algorithm>
#include <array>

static constexpr std::array<std::string_view, 9> EDITS = {
    "new", "summary", "member", "member-del", "link", "unlink", "rename", "delete", "accept",
};
static constexpr std::array<std::string_view, 6> ON_SELECTION = {
    "summary", "member", "member-del", "link", "unlink", "rename",
};

static QString text_of(const std::string& text)
{
    return QString::fromStdString(text);
}

xdraft::gui::Refusal xdraft::gui::ProjectPage::refusal_(const std::function<void(void)>& run)
{
    try {
        run();
    } catch (const utils::exception::IException& e) {
        return std::string(e.info());
    } catch (const std::exception& e) {
        return std::string(e.what());
    }
    return std::nullopt;
}

void xdraft::gui::ProjectPage::attempt_(const std::function<void(void)>& run)
{
    const xdraft::gui::Refusal refusal = this->refusal_(run);

    if (refusal.has_value()) this->toast_(text_of(*refusal), x::ui::Tone::Danger);
}

void xdraft::gui::ProjectPage::act(std::string_view action)
{
    const bool edits = std::ranges::find(EDITS, action) != EDITS.end();
    const bool about = std::ranges::find(ON_SELECTION, action) != ON_SELECTION.end() || action == "delete";

    if (edits && this->_board.map()) {
        this->toast_("The map is what the code says: edit the design", x::ui::Tone::Warn);
        return;
    }
    if (about && this->_selected.empty()) {
        this->toast_("Select an element first", x::ui::Tone::Muted);
        return;
    }
    this->attempt_([this, action]() {
        if (action == "new") this->create_(this->selectedModule_());
        else if (action == "summary") this->editSummary_();
        else if (action == "member") this->editMember_();
        else if (action == "member-del") this->removeMember_();
        else if (action == "link") this->link_();
        else if (action == "unlink") this->unlink_();
        else if (action == "rename") this->rename_();
        else if (action == "delete") this->remove_();
        else if (action == "undo") this->history_(false);
        else if (action == "redo") this->history_(true);
        else if (action == "accept") this->decide_(true);
        else if (action == "reject") this->decide_(false);
        else if (action == "proposals") this->_side->setCurrentIndex(2);
        else if (action == "gaps") this->_side->setCurrentIndex(3);
        else if (action == "scan") this->scan_();
        else if (action == "export") this->export_();
        else if (action == "generate") this->generate_();
        else if (action == "accept-gap") this->acceptGaps_();
        else if (action == "zoom-in") this->_canvas->zoom(1.2);
        else if (action == "zoom-out") this->_canvas->zoom(1.0 / 1.2);
        else if (action == "search") this->focusSearch_();
        else if (action == "check" || action == "refresh") this->checkAgain_(action == "check");
        else if (action == "view") this->switchView_();
    });
}

std::string xdraft::gui::ProjectPage::selectedModule_(void) const
{
    const auto it = this->_board.elements().find(this->_selected);

    if (it != this->_board.elements().end() && it->second.kind == xdraft::model::MODULE_KIND) return this->_selected;
    return xdraft::model::module_of(this->_selected);
}

void xdraft::gui::ProjectPage::focusSearch_(void)
{
    this->_search->setFocus();
    this->_search->selectAll();
}

void xdraft::gui::ProjectPage::checkAgain_(const bool show)
{
    (void)this->_board.refresh();
    this->reload();
    if (show) this->_side->setCurrentIndex(1);
}

void xdraft::gui::ProjectPage::switchView_(void)
{
    this->_board.setMap(!this->_board.map());
    this->reload();
}

void xdraft::gui::ProjectPage::edit_(const xdraft::model::Value& ops)
{
    const std::size_t count = this->_board.edit(ops).size();

    this->reload();
    if (count == 0) this->toast_("Nothing changed", x::ui::Tone::Muted);
}

void xdraft::gui::ProjectPage::create_(const std::string& module)
{
    const std::vector<xdraft::gui::Choice> kinds = this->kinds_();

    if (kinds.empty()) return;
    (void)xdraft::gui::ask_element(this, kinds, text_of(module.empty() ? "" : module + "/"), [this](const xdraft::gui::Created& created) {
        return this->refusal_([this, &created]() {
            this->edit_({{"op", "add"}, {"id", created.id}, {"kind", created.kind}, {"summary", ""}});
            this->select(created.id);
        });
    });
}

void xdraft::gui::ProjectPage::editSummary_(void)
{
    const std::string id = this->_selected;
    std::string shown = this->_board.elements().at(id).summary;

    (void)xdraft::gui::ask_text(this, "Summary of " + text_of(id), "Summary", text_of(shown), true, [this, &id, &shown](const std::string& text) {
        std::string now = shown;
        const xdraft::gui::Refusal refusal = this->refusal_([this, &id, &now]() {
            (void)this->_board.refresh();
            now = this->_board.elements().contains(id) ? this->_board.elements().at(id).summary : now;
        });

        if (refusal.has_value()) return refusal;
        // Written by someone else while this one was typed: said once, the next OK replaces it
        if (now != shown) {
            shown = now;
            return xdraft::gui::Refusal("It was changed meanwhile to: " + now + "\nOK again writes yours.");
        }
        return this->refusal_([this, &id, &text]() {this->edit_({{"op", "set"}, {"id", id}, {"summary", text}});});
    });
}

void xdraft::gui::ProjectPage::editMember_(void)
{
    const std::string id = this->_selected;

    (void)xdraft::gui::ask_text(this, "Member of " + text_of(id),
        "+ name(arg: Type): Type - summary\nThe same name and parameter types replace the member", "+ ", false,
        [this, &id](const std::string& text) {
            return this->refusal_([this, &id, &text]() {
                const xdraft::model::Member member = xdraft::model::parse_member(text);
                this->edit_({{"op", "member_put"}, {"id", id}, {"member", xdraft::model::to_value(member)}});
            });
        });
}

void xdraft::gui::ProjectPage::removeMember_(void)
{
    const std::string id = this->_selected;
    const std::vector<xdraft::model::Member> members = this->_board.elements().at(id).members;
    QStringList choices;

    if (members.empty()) {
        this->toast_("It has no member", x::ui::Tone::Muted);
        return;
    }
    for (const xdraft::model::Member& member: members)
        choices.push_back(text_of(xdraft::model::member_text(member)));

    const std::optional<std::size_t> chosen = xdraft::gui::ask_choice(this, "Remove a member of " + text_of(id), "Member", choices);
    if (!chosen.has_value()) return;

    xdraft::model::Value op = {{"op", "member_remove"}, {"id", id}, {"name", members[*chosen].name}};
    op["params"] = xdraft::model::Value::array();
    for (const xdraft::model::Param& param: members[*chosen].params)
        op["params"].push_back(param.type);
    this->edit_(op);
}

void xdraft::gui::ProjectPage::link_(void)
{
    const std::string id = this->_selected;
    std::vector<xdraft::gui::Choice> kinds;
    std::vector<std::string> targets;

    for (const xdraft::pack::LinkType* link: this->_board.packs().links())
        kinds.push_back({link->name, link->title.empty() ? link->name : link->title});
    for (const auto &[target, element]: this->_board.elements())
        if (target != id) targets.push_back(target);

    (void)xdraft::gui::ask_link(this, "Link from " + text_of(id), kinds, targets, [this, &id](const xdraft::gui::Linked& linked) {
        return this->refusal_([this, &id, &linked]() {this->edit_({{"op", "link"}, {"id", id}, {"kind", linked.kind}, {"to", linked.to}});});
    });
}

void xdraft::gui::ProjectPage::unlink_(void)
{
    const std::string id = this->_selected;
    const std::vector<xdraft::model::Link> links = this->_board.elements().at(id).links;
    QStringList choices;

    if (links.empty()) {
        this->toast_("It has no link of its own", x::ui::Tone::Muted);
        return;
    }
    for (const xdraft::model::Link& link: links)
        choices.push_back(text_of(link.kind + " " + link.to));

    const std::optional<std::size_t> chosen = xdraft::gui::ask_choice(this, "Remove a link of " + text_of(id), "Link", choices);
    if (chosen.has_value()) this->edit_({{"op", "unlink"}, {"id", id}, {"kind", links[*chosen].kind}, {"to", links[*chosen].to}});
}

void xdraft::gui::ProjectPage::rename_(void)
{
    const std::string id = this->_selected;

    (void)xdraft::gui::ask_text(this, "Rename or move " + text_of(id), "New id", text_of(id), false, [this, &id](const std::string& text) {
        if (text.empty() || text == id) return xdraft::gui::Refusal();
        return this->refusal_([this, &id, &text]() {
            this->edit_({{"op", "rename"}, {"id", id}, {"to", text}});
            this->select(text);
        });
    });
}

// Every selected element, in one undo step. What a removed module holds goes with it
void xdraft::gui::ProjectPage::remove_(void)
{
    std::vector<std::string> ids = this->_chosen;
    xdraft::model::Value ops = xdraft::model::Value::array();

    std::ranges::sort(ids); // a module before what it holds
    std::vector<std::string> tops;
    for (const std::string& id: ids)
        if (std::ranges::none_of(tops, [&id](const std::string& top) {return xdraft::model::is_under(id, top);})) tops.push_back(id);
    for (const std::string& id: tops)
        ops.push_back({{"op", "remove"}, {"id", id}});

    const QString question = tops.size() == 1 ? "Remove " + text_of(tops.front()) + "?" : QString("Remove %1 elements?").arg(tops.size());
    const std::string changes = xdraft::model::changes_text(this->_board.preview(ops));
    if (x::ui::confirm(this->window(), this->_texts, question, text_of(changes), true)) this->edit_(ops);
}

void xdraft::gui::ProjectPage::history_(const bool redo)
{
    const std::string word = redo ? "redo" : "undo";
    const bool done = redo ? this->_board.redo() : this->_board.undo();

    this->reload();
    if (!done) this->toast_(text_of("Nothing to " + word), x::ui::Tone::Muted);
}

void xdraft::gui::ProjectPage::decide_(const bool accept)
{
    const std::string id = this->chosenProposal_();

    if (id.empty()) {
        this->toast_("No proposal waiting", x::ui::Tone::Muted);
        return;
    }
    if (accept) {
        (void)this->_board.accept(id);
        this->reload();
        this->toast_("Accepted: undo takes it back", x::ui::Tone::Ok);
        return;
    }
    if (!x::ui::confirm(this->window(), this->_texts, "Reject this proposal?", "It is deleted.", true)) return;
    this->_board.reject(id);
    this->reload();
}

// From the map view too: what changes is the design
void xdraft::gui::ProjectPage::acceptGaps_(void)
{
    std::vector<std::string> ids;

    for (const QTreeWidgetItem* item: this->_gaps->selectedItems())
        ids.push_back(item->data(1, Qt::UserRole).toString().toStdString());
    if (ids.empty()) {
        this->toast_("Choose a gap first", x::ui::Tone::Muted);
        return;
    }

    const std::size_t count = this->_board.acceptGaps(ids).size();

    this->reload();
    if (count == 0) this->toast_("Nothing changed", x::ui::Tone::Muted);
    else this->toast_("Accepted: undo takes it back", x::ui::Tone::Ok);
}

void xdraft::gui::ProjectPage::scan_(void)
{
    QApplication::setOverrideCursor(Qt::WaitCursor);
    try {
        const xdraft::scan::Report report = this->_board.scan();

        QApplication::restoreOverrideCursor();
        this->reload();
        this->_side->setCurrentIndex(3);
        this->toast_(text_of(xdraft::scan::report_text(report)), x::ui::Tone::Ok);
    } catch (...) {
        QApplication::restoreOverrideCursor();
        throw; // shown by attempt_
    }
}
