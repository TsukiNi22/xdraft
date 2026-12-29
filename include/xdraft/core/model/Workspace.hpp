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
##  @file Workspace.hpp

File Description:
##  An open project: every edit of every front-end goes through it
\**************************************************************/

#ifndef WORKSPACE_H
    #define WORKSPACE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard, _cold
    #include "ModelType.hpp"     // xdraft::model::Project, Changeset, Positions, Value
    #include <string_view>       // std::string_view
    #include <filesystem>        // std::filesystem::path
    #include <string>            // std::string
    #include <vector>            // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::model { // namespace start

// What one undo takes back
struct Step {
    xdraft::model::Changeset changes; // of the elements
    std::string view; // of the places, empty: nothing moved
    xdraft::model::Positions before; // places the step took
    xdraft::model::Positions after; // places the step gave
};

    //----------------------------------------------------------------//
    /* CLASS */

/*
 * Each edit is made on the files as they are now, under a lock shared by every process: an editor and an
 * AI can work on one project. Not thread safe
*/
class Workspace {
    private:
        std::filesystem::path _folder;
        std::filesystem::path _runtime; // folder of the locks
        xdraft::model::Project _project;
        std::string _signature; // of the files read
        std::vector<xdraft::model::Step> _undo;
        std::vector<xdraft::model::Step> _redo;

        // ---------- Pre-Function -------- //
        /* tools */
        void commit_(const xdraft::model::Changeset& changes, std::string_view author, std::string_view action);
        void place_(std::string_view view, const xdraft::model::Positions& taken, const xdraft::model::Positions& given);
        void push_(xdraft::model::Step step);
        bool step_(std::vector<xdraft::model::Step>& from, std::vector<xdraft::model::Step>& to, const bool reverse, std::string_view author);

    public:
        // ---------- Pre-Function -------- //
        /* files */
        bool refresh(void); // true: the files changed and were read again
        /* edits: throw and change nothing on an invalid operation */
        // `placed`: places of the design given by the same step (an element added where it was asked)
        xdraft::model::Changeset edit(const xdraft::model::Value& ops, std::string_view author, const xdraft::model::Positions& placed = {});
        _nodiscard xdraft::model::Changeset preview(const xdraft::model::Value& ops); // nothing written
        xdraft::model::Changeset replaceDesign(const xdraft::model::Elements& design, std::string_view author); // restore of a version
        xdraft::model::Changeset replaceMap(const xdraft::model::Elements& map, std::string_view author); // result of a scan
        /* setter */
        void setPositions(std::string_view view, const xdraft::model::Positions& positions); // merged, one undo step
        void setSetting(std::string_view key, const xdraft::model::Value& value); // of project.toml
        /* journal */
        _nodiscard std::vector<xdraft::model::Value> history(const std::size_t count) const; // newest last
        _nodiscard bool movesOnly(const bool redo) const; // the step undo (or redo) would take only moves elements

        // ------------ Function ---------- //
        /* edits */
        inline bool undo(std::string_view author) {return this->step_(this->_undo, this->_redo, true, author);}; // false: nothing to undo
        inline bool redo(std::string_view author) {return this->step_(this->_redo, this->_undo, false, author);};
        /* getter */
        // The next step moves and changes no element: allowed on the map too
        _nodiscard inline const xdraft::model::Project& project(void) const {return this->_project;};
        _nodiscard inline const std::filesystem::path& folder(void) const   {return this->_folder;};
        _nodiscard inline bool canUndo(void) const                          {return !this->_undo.empty();};
        _nodiscard inline bool canRedo(void) const                          {return !this->_redo.empty();};
        _nodiscard inline const std::string& stamp(void) const              {return this->_signature;};

        // ---------- Constructor --------- //
        // `runtime`: empty for the folder of the user
        explicit Workspace(std::filesystem::path folder, std::filesystem::path runtime = {});
};

} // namespace end

#endif /* WORKSPACE_H */
