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
##  @file Screen.hpp

File Description:
##  The terminal editor: the tree of the design, the findings of the checks, the proposals that wait
\**************************************************************/

#ifndef SCREEN_H
    #define SCREEN_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                      // _nodiscard, _cold
    #include "../../core/model/proposals.hpp"       // xdraft::model::Proposal, Workspace
    #include "../../core/check/CheckType.hpp"       // xdraft::check::Finding
    #include "../../core/pack/PackSet.hpp"          // xdraft::pack::PackSet
    #include "../../core/scan/gaps.hpp"             // xdraft::scan::Gap
    #include <x/term/tui/terminal/capabilities.hpp> // x::term::Capabilities
    #include <x/term/tui/widget/Dialog.hpp>         // x::term::Dialog
    #include <x/term/tui/theme/Theme.hpp>           // x::term::Theme, Tone
    #include <x/term/tui/widget/Hits.hpp>           // x::term::Hits
    #include <x/term/tui/widget/List.hpp>           // x::term::List
    #include <x/term/grid/Grid.hpp>                 // x::term::Grid, Rect, Point
    #include <string_view>                          // std::string_view
    #include <filesystem>                           // std::filesystem::path
    #include <functional>                           // std::function
    #include <optional>                             // std::optional
    #include <string>                               // std::string
    #include <vector>                               // std::vector

    //----------------------------------------------------------------//
    /* ENUM */

namespace xdraft::tty { // namespace start

enum class Tab {
    Tree,
    Checks,
    Proposals,
    Gaps,
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// A key of one of the actions shared by the editors
bool is_action(const x::term::Event& event, std::string_view id);

    //----------------------------------------------------------------//
    /* CLASS */

// No terminal here: events in, a grid out
class Screen {
    private:
        xdraft::model::Workspace& _workspace;
        std::filesystem::path _trustFile;
        xdraft::pack::PackSet _packs;
        x::term::Capabilities _capabilities; // of the terminal, the colors are fitted to it
        x::term::Theme _theme;
        bool _light = false;
        xdraft::tty::Tab _tab = xdraft::tty::Tab::Tree;
        bool _map = false; // the map of the code instead of the design
        bool _done = false;
        std::string _filter; // of the tree
        std::string _message;
        x::term::Tone _tone = x::term::Tone::Muted; // of the message
        std::vector<std::string> _ids; // rows of the tree
        std::vector<xdraft::check::Finding> _findings;
        std::vector<xdraft::model::Proposal> _proposals;
        std::vector<xdraft::scan::Gap> _gaps; // of the design and the map
        x::term::List _tree;
        x::term::List _checks;
        x::term::List _waiting; // proposals
        x::term::List _differences; // gaps
        x::term::Hits _hits;
        int _scroll = 0; // of the details
        std::optional<x::term::Dialog> _dialog;
        std::function<void(const std::string&)> _accepted; // of the dialog, given what was typed
        std::string _asked; // title of an input dialog, empty: another one

        // ---------- Pre-Function -------- //
        /* state */
        void reload_(void);
        void select_(std::string_view id);
        void note_(std::string text, const x::term::Tone tone);
        /* dialogs */
        void ask_(std::string title, std::string_view initial, std::function<void(const std::string&)> run);
        void confirm_(std::string title, std::vector<std::string> lines, std::function<void(void)> run);
        /* actions */
        bool guarded_(const std::function<void(void)>& run); // false: it failed, the message says why
        void answer_(const x::term::Event& event); // of the open dialog
        void edit_(const xdraft::model::Value& ops);
        bool common_(const x::term::Event& event);
        void treeEvent_(const x::term::Event& event);
        void editEvent_(const x::term::Event& event);
        void checksEvent_(const x::term::Event& event);
        void proposalsEvent_(const x::term::Event& event);
        void gapsEvent_(const x::term::Event& event);
        void scan_(void); // the linked code into the map
        void help_(void);
        /* drawing */
        void drawTree_(x::term::Grid& grid, const x::term::Rect& area);
        void drawChecks_(x::term::Grid& grid, const x::term::Rect& area);
        void drawProposals_(x::term::Grid& grid, const x::term::Rect& area);
        void drawGaps_(x::term::Grid& grid, const x::term::Rect& area);
        void drawStatus_(x::term::Grid& grid, const x::term::Rect& row);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::string selected_(void) const                {return this->_tree.selected() < this->_ids.size() ? this->_ids[this->_tree.selected()] : std::string();}; // empty: nothing
        _nodiscard inline const xdraft::model::Elements& view_(void) const {return this->_map ? this->_workspace.project().map : this->_workspace.project().design;};

    public:
        // ---------- Pre-Function -------- //
        void handle(const x::term::Event& event);
        std::optional<x::term::Point> draw(x::term::Grid& grid); // returns the cursor
        bool refresh(void); // true: the files changed, to draw again

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool done(void) const                  {return this->_done;};
        _nodiscard inline xdraft::tty::Tab tab(void) const       {return this->_tab;};
        _nodiscard inline const std::string& message(void) const {return this->_message;};

        // ---------- Constructor --------- //
        Screen(xdraft::model::Workspace& workspace, std::filesystem::path trustFile, const x::term::Capabilities& capabilities);
};

} // namespace end

#endif /* SCREEN_H */
