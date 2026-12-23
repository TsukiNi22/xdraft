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
##  @file gaps.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/scan/Scanner.hpp"
#include "xdraft/ui/tty/Screen.hpp"
#include <x/term/tui/widget/frame.hpp>

void xdraft::tty::Screen::scan_(void)
{
    const xdraft::scan::Report report = xdraft::scan::scan_project(this->_workspace, "tty");

    // the scan may have found languages whose pack was enabled by the link
    this->_packs = xdraft::pack::PackSet(this->_workspace.project().config.packs,
        xdraft::pack::project_folders(this->_workspace.folder()));
    this->reload_();
    this->_tab = xdraft::tty::Tab::Gaps;
    this->note_(std::to_string(report.files) + " file(s) read, " + std::to_string(report.changed) + " element(s) changed",
        report.partial.empty() ? x::term::Tone::Ok : x::term::Tone::Warn);
}

void xdraft::tty::Screen::gapsEvent_(const x::term::Event& event)
{
    if (this->_differences.handle(event) || this->_differences.selected() >= this->_gaps.size()) return;

    const xdraft::scan::Gap gap = this->_gaps[this->_differences.selected()];
    if (x::term::is_key(event, "enter")) {
        this->_tab = xdraft::tty::Tab::Tree;
        this->_filter.clear();
        // an element the design lacks is only on the map
        this->_map = !this->_workspace.project().design.contains(gap.element);
        this->reload_();
        this->select_(gap.element);
    } else if (xdraft::tty::is_action(event, "accept")) {
        const xdraft::model::Value ops = xdraft::scan::accept_operations(this->_workspace.project(), this->_packs,
            {xdraft::scan::id_of(gap)});
        (void)this->_workspace.edit(ops, "tty");
        this->reload_();
        this->note_("accepted: " + gap.message + " (u undoes)", x::term::Tone::Ok);
    }
}

void xdraft::tty::Screen::drawGaps_(x::term::Grid& grid, const x::term::Rect& area)
{
    const x::term::Rect inside = x::term::draw_frame(grid, area, "Gaps", this->_theme);

    if (this->_gaps.empty()) {
        const char* text = this->_workspace.project().map.empty()
            ? "no map: xdraft link-project <path>, then s" : "no gap: the design and the map agree";
        (void)grid.text(inside.x, inside.y, text, this->_theme.style(x::term::Tone::Muted), inside.w);
        return;
    }
    this->_differences.draw(grid, inside, [this](const std::size_t row) {
        const xdraft::scan::Gap& gap = this->_gaps[row];
        return x::term::ListRow{gap.element + "  " + gap.message, gap.code, x::term::Tone::Normal};
    }, this->_theme);
}
