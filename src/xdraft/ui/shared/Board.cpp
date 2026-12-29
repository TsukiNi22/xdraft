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
##  @file Board.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/check/checks.hpp"
#include "xdraft/ui/shared/Board.hpp"
#include "xdraft/core/view/view.hpp"
#include <algorithm>

xdraft::ui::Board::Board(const std::filesystem::path& folder, std::filesystem::path trustFile, std::string author,
    const std::filesystem::path& runtime)
: _workspace{folder, runtime}, _trustFile{std::move(trustFile)}, _author{std::move(author)}
{
    this->reload_();
}

// The packs too: the project may name new ones
void xdraft::ui::Board::reload_(void)
{
    const xdraft::model::Project& project = this->_workspace.project();

    this->_packs = xdraft::pack::PackSet(project.config.packs, xdraft::pack::project_folders(this->_workspace.folder()));
    this->_findings = xdraft::check::run_checks(project, this->_packs,
        {.view = this->_map ? "map" : "design", .trustFile = this->_trustFile, .scripts = false});
    this->_proposals = xdraft::model::list_proposals(this->_workspace.folder());
    this->_gaps = xdraft::scan::gaps_of(project, this->_packs);
}

void xdraft::ui::Board::writable_(void) const
{
    if (this->_map)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "the map is what the code says: edit the design");
}

// The proposals of an AI are no file of the model: they are compared on their own
bool xdraft::ui::Board::refresh(void)
{
    const bool changed = this->_workspace.refresh();
    const std::vector<xdraft::model::Proposal> waiting = xdraft::model::list_proposals(this->_workspace.folder());

    if (!changed && std::ranges::equal(waiting, this->_proposals, {}, &xdraft::model::Proposal::id, &xdraft::model::Proposal::id))
        return false;
    this->reload_();
    return true;
}

xdraft::model::Changeset xdraft::ui::Board::edit(const xdraft::model::Value& ops, const xdraft::model::Positions& placed)
{
    this->writable_();

    const xdraft::model::Changeset changes = this->_workspace.edit(ops, this->_author, placed);
    this->reload_();
    return changes;
}

xdraft::model::Changeset xdraft::ui::Board::preview(const xdraft::model::Value& ops)
{
    this->writable_();
    return this->_workspace.preview(ops);
}

bool xdraft::ui::Board::undo(void)
{
    if (!this->_workspace.movesOnly(false)) this->writable_();

    const bool done = this->_workspace.undo(this->_author);
    this->reload_();
    return done;
}

bool xdraft::ui::Board::redo(void)
{
    if (!this->_workspace.movesOnly(true)) this->writable_();

    const bool done = this->_workspace.redo(this->_author);
    this->reload_();
    return done;
}

void xdraft::ui::Board::moveAll(const std::vector<std::string>& ids, const double dx, const double dy)
{
    const xdraft::view::View shown = this->view();
    xdraft::model::Positions positions;

    // A module and what it holds may both be picked: each place is taken from the same view
    for (const std::string& id: ids)
        positions.merge(xdraft::view::moved(shown, id, dx, dy));
    if (positions.empty()) return;
    this->_workspace.setPositions(this->_map ? "map" : "design", positions);
    this->reload_();
}

void xdraft::ui::Board::setMap(const bool map)
{
    this->_map = map;
    this->reload_();
}

xdraft::model::Changeset xdraft::ui::Board::accept(std::string_view id)
{
    const xdraft::model::Changeset changes = xdraft::model::accept_proposal(this->_workspace, id, this->_author);

    this->reload_();
    return changes;
}

void xdraft::ui::Board::reject(std::string_view id)
{
    xdraft::model::reject_proposal(this->_workspace.folder(), id);
    this->reload_();
}

xdraft::scan::Report xdraft::ui::Board::scan(void)
{
    const xdraft::scan::Report report = xdraft::scan::scan_project(this->_workspace, this->_author);

    this->reload_();
    return report;
}

// From the map view too: what is written is the design
xdraft::model::Changeset xdraft::ui::Board::acceptGaps(const std::vector<std::string>& ids)
{
    const xdraft::model::Value ops = xdraft::scan::accept_operations(this->_workspace.project(), this->_packs, ids);
    const xdraft::model::Changeset changes = this->_workspace.edit(ops, this->_author);

    this->reload_();
    return changes;
}

std::string xdraft::ui::Board::describe(const xdraft::model::Proposal& proposal)
{
    if (this->_map) return "Show the design to see what it changes";

    try {
        return xdraft::model::changes_text(this->preview(proposal.ops)) + "\n" + proposal.ops.dump(2);
    } catch (const utils::exception::IException& e) {
        return "It no longer applies: " + std::string(e.info()) + "\n" + proposal.ops.dump(2);
    }
}

xdraft::view::View xdraft::ui::Board::view(void) const
{
    const xdraft::model::Project& project = this->_workspace.project();
    const auto it = project.layout.find(this->_map ? "map" : "design");

    return xdraft::view::build_view(this->elements(), it != project.layout.end() ? it->second : xdraft::model::Positions{},
        this->_packs, this->_findings);
}
