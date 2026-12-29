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
##  @file Board.hpp

File Description:
##  One open project as a node editor shows it, shared by the window and the web server
\**************************************************************/

#ifndef BOARD_H
    #define BOARD_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                     // _nodiscard
    #include "../../core/model/proposals.hpp"      // xdraft::model::Proposal
    #include "../../core/model/Workspace.hpp"      // xdraft::model::Workspace
    #include "../../core/check/CheckType.hpp"      // xdraft::check::Finding
    #include "../../core/view/ViewType.hpp"        // xdraft::view::View
    #include "../../core/scan/Scanner.hpp"         // xdraft::scan::Report
    #include "../../core/pack/PackSet.hpp"         // xdraft::pack::PackSet
    #include "../../core/scan/gaps.hpp"            // xdraft::scan::Gap
    #include <string_view>                         // std::string_view
    #include <filesystem>                          // std::filesystem::path
    #include <string>                              // std::string
    #include <vector>                              // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::ui { // namespace start

// The checks and the proposals follow every edit, whoever made it. Not thread safe
class Board {
    private:
        xdraft::model::Workspace _workspace;
        std::filesystem::path _trustFile;
        std::string _author; // of the edits: "gui", "web"
        xdraft::pack::PackSet _packs;
        std::vector<xdraft::check::Finding> _findings;
        std::vector<xdraft::model::Proposal> _proposals;
        std::vector<xdraft::scan::Gap> _gaps; // of the design and the map
        bool _map = false; // the map of the code instead of the design
        // ---------- Pre-Function -------- //
        void reload_(void);
        void writable_(void) const; // throws InvalidAction on the map
    public:
        // ---------- Pre-Function -------- //
        bool refresh(void); // true: something changed outside of this board
        /* edits: each one reloads what is shown */
        // `placed`: where new elements go on the design, same undo step
        xdraft::model::Changeset edit(const xdraft::model::Value& ops, const xdraft::model::Positions& placed = {});
        _nodiscard xdraft::model::Changeset preview(const xdraft::model::Value& ops); // nothing written
        bool undo(void); // false: nothing to undo
        bool redo(void);
        void moveAll(const std::vector<std::string>& ids, const double dx, const double dy); // of boxes or modules, one undo step
        void setMap(const bool map);
        /* proposals */
        xdraft::model::Changeset accept(std::string_view id);
        void reject(std::string_view id);
        /* code */
        xdraft::scan::Report scan(void); // the linked code into the map
        xdraft::model::Changeset acceptGaps(const std::vector<std::string>& ids); // the design follows the code
        /* getter */
        _nodiscard xdraft::view::View view(void) const;
        _nodiscard std::string describe(const xdraft::model::Proposal& proposal); // what accepting it would change
        // ------------ Function ---------- //
        /* edits */
        inline void move(std::string_view id, const double dx, const double dy) {this->moveAll({std::string(id)}, dx, dy);};
        /* getter */
        _nodiscard inline const xdraft::model::Elements& elements(void) const               {return this->_map ? this->_workspace.project().map : this->_workspace.project().design;}; // of the view shown
        _nodiscard inline bool map(void) const                                              {return this->_map;};
        _nodiscard inline const xdraft::model::Project& project(void) const                 {return this->_workspace.project();};
        _nodiscard inline const std::filesystem::path& folder(void) const                   {return this->_workspace.folder();};
        _nodiscard inline const xdraft::pack::PackSet& packs(void) const                    {return this->_packs;};
        _nodiscard inline const std::vector<xdraft::check::Finding>& findings(void) const   {return this->_findings;};
        _nodiscard inline const std::vector<xdraft::model::Proposal>& proposals(void) const {return this->_proposals;};
        _nodiscard inline const std::vector<xdraft::scan::Gap>& gaps(void) const            {return this->_gaps;};
        _nodiscard inline const std::string& stamp(void) const                              {return this->_workspace.stamp();};
        _nodiscard inline bool canUndo(void) const                                          {return this->_workspace.canUndo();};
        _nodiscard inline bool canRedo(void) const                                          {return this->_workspace.canRedo();};
        // ---------- Constructor --------- //
        // `runtime`: empty for the folder of the user
        Board(const std::filesystem::path& folder, std::filesystem::path trustFile, std::string author,
            const std::filesystem::path& runtime = {});
};

} // namespace end

#endif /* BOARD_H */
