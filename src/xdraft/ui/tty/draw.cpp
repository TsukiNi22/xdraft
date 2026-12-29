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
##  @file draw.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/ui/tty/Screen.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <x/term/text/layout.hpp>
#include <algorithm>
#include <array>

static constexpr int LIST_MINIMUM = 24; // columns of the tree
static constexpr int MESSAGE_ROWS = 4; // a longer message is cut

static x::term::Tone tone_of(std::string_view severity)
{
    if (severity == "error") return x::term::Tone::Danger;
    return severity == "warning" ? x::term::Tone::Warn : x::term::Tone::Info;
}

static std::vector<std::string> lines_of(const std::string& text)
{
    std::vector<std::string> lines;

    for (std::size_t start = 0; start < text.size();) {
        const std::size_t end = std::min(text.find('\n', start), text.size());
        lines.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    return lines;
}

void xdraft::tty::Screen::drawTree_(x::term::Grid& grid, const x::term::Rect& area)
{
    const int width = std::min(std::max(LIST_MINIMUM, area.w * 2 / 5), area.w);
    const xdraft::model::Elements& elements = this->view_();
    const std::string selected = this->selected_();
    const x::term::Rect tree = x::term::draw_frame(grid, {area.x, area.y, width, area.h},
        this->_workspace.project().config.name, this->_theme, x::term::Border::Rounded, this->_map ? "map" : "design");

    this->_tree.draw(grid, tree, [this, &elements](const std::size_t row) {
        const std::string& id = this->_ids[row];
        const xdraft::model::Element& element = elements.at(id);
        const bool isModule = element.kind == xdraft::model::MODULE_KIND;
        x::term::ListRow line{std::string(static_cast<std::size_t>(std::ranges::count(id, '/')) * 2, ' ')
            + xdraft::model::name_of(id) + (isModule ? "/" : ""), isModule ? "" : element.kind, x::term::Tone::Normal};

        // The mark says it, the color alone would not
        for (const xdraft::check::Finding& finding: this->_findings) {
            if (finding.element != id || finding.severity == "info") continue;
            line.right += " !";
            line.tone = tone_of(finding.severity);
            break;
        }
        return line;
    }, this->_theme);
    if (width >= area.w) return;

    const x::term::Rect details = x::term::draw_frame(grid, {area.x + width, area.y, area.w - width, area.h},
        selected, this->_theme);
    if (selected.empty()) {
        (void)grid.text(details.x, details.y, this->_filter.empty() ? "nothing yet: n adds an element" : "no id holds the text",
            this->_theme.style(x::term::Tone::Muted), details.w);
        return;
    }

    std::vector<std::string> whole = lines_of(xdraft::model::element_text(elements, selected));
    std::vector<std::string> lines;
    for (const xdraft::check::Finding& finding: this->_findings)
        if (finding.element == selected) whole.push_back("! " + finding.severity + ": " + finding.message);
    // Nothing is cut at the right border: a long line goes on below
    for (const std::string& line: whole) {
        if (line.size() <= static_cast<std::size_t>(std::max(details.w, 0))) lines.push_back(line);
        else std::ranges::move(x::term::wrap_text(line, details.w), std::back_inserter(lines));
    }
    this->_scroll = std::clamp(this->_scroll, 0, std::max(0, static_cast<int>(lines.size()) - details.h));
    for (int row = 0; row < details.h && this->_scroll + row < static_cast<int>(lines.size()); ++row)
        (void)grid.text(details.x, details.y + row, lines[static_cast<std::size_t>(this->_scroll + row)],
            this->_theme.style(), details.w);
}

void xdraft::tty::Screen::drawChecks_(x::term::Grid& grid, const x::term::Rect& area)
{
    const x::term::Rect inside = x::term::draw_frame(grid, area, "Checks", this->_theme);

    if (this->_findings.empty()) {
        (void)grid.text(inside.x, inside.y, "no finding", this->_theme.style(x::term::Tone::Ok), inside.w);
        return;
    }
    this->_checks.draw(grid, inside, [this](const std::size_t row) {
        const xdraft::check::Finding& finding = this->_findings[row];
        return x::term::ListRow{(finding.element.empty() ? "" : finding.element + "  ") + finding.message,
            finding.severity + " " + finding.code, tone_of(finding.severity)};
    }, this->_theme);
}

void xdraft::tty::Screen::drawProposals_(x::term::Grid& grid, const x::term::Rect& area)
{
    const x::term::Rect inside = x::term::draw_frame(grid, area, "Proposals", this->_theme);

    if (this->_proposals.empty()) {
        (void)grid.text(inside.x, inside.y, "nothing waits", this->_theme.style(x::term::Tone::Muted), inside.w);
        return;
    }
    this->_waiting.draw(grid, inside, [this](const std::size_t row) {
        const xdraft::model::Proposal& proposal = this->_proposals[row];
        return x::term::ListRow{proposal.summary, proposal.author + " " + std::to_string(proposal.ops.size()),
            x::term::Tone::Normal};
    }, this->_theme);
}

void xdraft::tty::Screen::drawStatus_(x::term::Grid& grid, const x::term::Rect& row)
{
    const std::string text = this->_message.empty() && !this->_filter.empty() ? "shown: ids that hold '" + this->_filter + "'"
        : this->_message;

    const int width = std::max(row.w - 2, 0);
    if (text.empty() || width == 0) return;

    // A long reason takes the rows above, over the bottom of the panel
    const std::vector<std::string> lines = x::term::wrap_text(text, width);
    const int count = std::min({static_cast<int>(lines.size()), MESSAGE_ROWS, row.y});
    for (int i = 0; i < count; ++i) {
        const int y = row.y - count + 1 + i;
        grid.fill({row.x, y, row.w, 1}, this->_theme.style());
        (void)grid.text(row.x + 1, y, lines[static_cast<std::size_t>(i)], this->_theme.style(this->_tone), width);
    }
}

std::optional<x::term::Point> xdraft::tty::Screen::draw(x::term::Grid& grid)
{
    const x::term::Size size = grid.size();
    const std::array<std::string, 4> tabs = {"Design", "Checks (" + std::to_string(this->_findings.size()) + ")",
        "Proposals (" + std::to_string(this->_proposals.size()) + ")", "Gaps (" + std::to_string(this->_gaps.size()) + ")"};
    const x::term::Rect area{0, 1, size.cols, std::max(size.rows - 3, 0)};
    std::vector<x::term::Hint> hints;

    this->_hits.clear();
    grid.fill({0, 0, size.cols, size.rows}, this->_theme.style());
    x::term::draw_tabs(grid, {0, 0, size.cols, 1}, tabs, static_cast<std::size_t>(this->_tab), this->_theme,
        &this->_hits, [this](const std::size_t tab) {this->_tab = static_cast<xdraft::tty::Tab>(tab);});
    switch (this->_tab) {
        case xdraft::tty::Tab::Tree:
            this->drawTree_(grid, area);
            hints = {{"n", "new", {}}, {"m", "member", {}}, {"l", "link", {}}, {"/", "search", {}}};
            break;
        case xdraft::tty::Tab::Checks:
            this->drawChecks_(grid, area);
            hints = {{"enter", "go to it", {}}};
            break;
        case xdraft::tty::Tab::Proposals:
            this->drawProposals_(grid, area);
            hints = {{"enter", "changes", {}}, {"a", "accept", {}}, {"x", "reject", {}}};
            break;
        case xdraft::tty::Tab::Gaps:
            this->drawGaps_(grid, area);
            hints = {{"enter", "go to it", {}}, {"a", "accept", {}}, {"s", "scan", {}}};
            break;
    }
    hints.push_back({"?", "help", {}});
    hints.push_back({"q", "quit", {}});
    this->drawStatus_(grid, {0, size.rows - 2, size.cols, 1});
    x::term::draw_hints(grid, {0, size.rows - 1, size.cols, 1}, hints, this->_theme);
    if (this->_dialog) return this->_dialog->draw(grid, this->_theme);
    return std::nullopt;
}
