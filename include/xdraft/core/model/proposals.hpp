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
##  @file proposals.hpp

File Description:
##  Edits proposed by an AI, applied only when you accept them
\**************************************************************/

#ifndef PROPOSALS_H
    #define PROPOSALS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "Workspace.hpp"   // xdraft::model::Workspace, Changeset, Value
    #include <string_view>     // std::string_view
    #include <filesystem>      // std::filesystem::path
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::model { // namespace start

struct Proposal {
    std::string id;
    std::string author;
    std::string created; // local time
    std::string summary;
    xdraft::model::Value ops = xdraft::model::Value::array();
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Checks that the operations apply today, then keeps them. Returns the id
std::string add_proposal(xdraft::model::Workspace& workspace, const xdraft::model::Value& ops, std::string_view summary, std::string_view author);
std::vector<xdraft::model::Proposal> list_proposals(const std::filesystem::path& folder); // oldest first
xdraft::model::Proposal load_proposal(const std::filesystem::path& folder, std::string_view id); // throws UnknownId, Parser
// Applies to the design as it is now, then removes the proposal. Kept when an operation no longer applies
xdraft::model::Changeset accept_proposal(xdraft::model::Workspace& workspace, std::string_view id, std::string_view author);
void reject_proposal(const std::filesystem::path& folder, std::string_view id);

} // namespace end

#endif /* PROPOSALS_H */
