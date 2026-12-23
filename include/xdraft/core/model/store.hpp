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
##  @file store.hpp

File Description:
##  The project folder: reading and writing of its files
\**************************************************************/

#ifndef STORE_H
    #define STORE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Project, Elements, Changeset, Positions
    #include <string_view>     // std::string_view
    #include <filesystem>      // std::filesystem::path
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::model { // namespace start

/* project */
xdraft::model::Project load_project(const std::filesystem::path& folder); // throws Read, Parser
// Refuses a folder that already holds a project
void create_project(const std::filesystem::path& folder, const std::string& name, const std::vector<std::string>& packs);
// The folder of `start`: itself, or the only *.xdraft of it or of a parent
std::filesystem::path find_project(const std::filesystem::path& start);
std::string signature(const std::filesystem::path& folder); // changes when a file of the model changes

/* writing */
// Writes the new state of every element of the changeset under <folder>/<view>, removes the gone ones
void write_elements(const std::filesystem::path& folder, std::string_view view, const xdraft::model::Changeset& changes);
void write_positions(const std::filesystem::path& folder, std::string_view view, const xdraft::model::Positions& positions);
void write_setting(const std::filesystem::path& folder, std::string_view key, const xdraft::model::Value& value); // of project.toml
void write_cycles(const std::filesystem::path& folder, const std::vector<std::vector<std::string>>& cycles); // scan.json

} // namespace end

#endif /* STORE_H */
