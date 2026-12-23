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
##  @file PackSet.hpp

File Description:
##  The packs of a project: loaded from the project and from the application
\**************************************************************/

#ifndef PACKSET_H
    #define PACKSET_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include "PackType.hpp"      // xdraft::pack::Pack, NodeType, LinkType, Template
    #include <string_view>       // std::string_view
    #include <filesystem>        // std::filesystem::path
    #include <string>            // std::string
    #include <vector>            // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::pack { // namespace start

/*
 * Packs in the order of their needs: a definition of a later pack replaces the one of an earlier pack.
 * A pack is data: nothing of it is executed
*/
class PackSet {
    private:
        std::vector<xdraft::pack::Pack> _packs;
        std::vector<std::string> _problems; // packs asked and not loaded, with why

        // ---------- Pre-Function -------- //
        /* loading */
        void load_(const std::string& name, const std::vector<std::filesystem::path>& folders, std::vector<std::string>& asked);

    public:
        // ---------- Pre-Function -------- //
        /* lookup: nullptr when no pack declares it */
        _nodiscard const xdraft::pack::NodeType* type(std::string_view name) const;
        _nodiscard const xdraft::pack::LinkType* link(std::string_view name) const;
        /* getter */
        _nodiscard std::vector<const xdraft::pack::NodeType*> types(void) const; // each name once
        _nodiscard std::vector<const xdraft::pack::LinkType*> links(void) const;
        _nodiscard std::vector<xdraft::model::Rule> rules(void) const;
        // Of one node type: from `pack`, or from the last pack that has some when empty
        _nodiscard std::vector<const xdraft::pack::Template*> templates(std::string_view type, std::string_view pack = "") const;
        /* tools */
        _nodiscard std::string category(std::string_view link) const; // "dependency" for an unknown link
        _nodiscard bool isBuiltin(std::string_view name) const; // a type of a language, not of the model

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::vector<xdraft::pack::Pack>& packs(void) const {return this->_packs;};
        _nodiscard inline const std::vector<std::string>& problems(void) const     {return this->_problems;};

        // ---------- Constructor --------- //
        PackSet(void) = default;
        // `base` then `names`, searched in the folders in order
        PackSet(const std::vector<std::string>& names, const std::vector<std::filesystem::path>& folders);
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

/* folders */
std::vector<std::filesystem::path> builtin_folders(void); // XDRAFT_PACKS, else the ones of the installation
std::vector<std::filesystem::path> project_folders(const std::filesystem::path& project); // the project first
std::vector<std::filesystem::path> pack_files(const std::filesystem::path& folder); // of it and of its sub folders
/* one file */
xdraft::pack::Pack load_pack(const std::filesystem::path& file); // throws Read, Parser
// Copies a valid pack in the project, `force` to replace one of the same name. Returns its name
std::string import_pack(const std::filesystem::path& project, const std::filesystem::path& file, const bool force);
void export_pack(const xdraft::pack::PackSet& packs, std::string_view name, const std::filesystem::path& to); // never overwrites
// Writes a first custom pack in the project and returns its file. Never overwrites
std::filesystem::path create_pack(const std::filesystem::path& project, std::string_view name);
/* list of project.toml */
// `packs` with `names` added. Throws UnknownId when one of them, or one it needs, can't be loaded
std::vector<std::string> enabled_packs(std::vector<std::string> packs, const std::vector<std::string>& names,
    const std::vector<std::filesystem::path>& folders);
std::vector<std::string> disabled_pack(std::vector<std::string> packs, std::string_view name); // throws UnknownId

} // namespace end

#endif /* PACKSET_H */
