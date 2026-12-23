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
##  @file proposals.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/proposals.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/stamp.hpp"

/* limits: an AI can't fill the disk */
static constexpr std::size_t PENDING_LIMIT = 100;
static constexpr std::size_t SIZE_LIMIT = 1024 * 1024;

std::string xdraft::model::add_proposal(xdraft::model::Workspace& workspace, const xdraft::model::Value& ops,
    std::string_view summary, std::string_view author)
{
    const std::filesystem::path folder = workspace.folder() / "proposals";

    if (xdraft::model::record_ids(folder).size() >= PENDING_LIMIT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::OutOfBounds,
            "too many proposals are waiting: accept or reject some first");
    if (ops.dump().size() + summary.size() > SIZE_LIMIT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::OutOfBounds, "the proposal is too large");
    if (workspace.preview(ops).empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the operations change nothing");
    return xdraft::model::add_record(folder, {
        {"author", std::string(author)},
        {"created", xdraft::model::now_text()},
        {"summary", std::string(summary)},
        {"ops", ops.is_array() ? ops : xdraft::model::Value::array({ops})},
    });
}

xdraft::model::Proposal xdraft::model::load_proposal(const std::filesystem::path& folder, std::string_view id)
{
    const xdraft::model::Value record = xdraft::model::read_record(folder / "proposals", id);

    return {
        .id = std::string(id),
        .author = xdraft::model::text_of(record, "author", id),
        .created = xdraft::model::text_of(record, "created", id),
        .summary = xdraft::model::text_of(record, "summary", id),
        .ops = record.value("ops", xdraft::model::Value::array()),
    };
}

std::vector<xdraft::model::Proposal> xdraft::model::list_proposals(const std::filesystem::path& folder)
{
    std::vector<xdraft::model::Proposal> proposals;

    // A broken file stays visible so it can be rejected
    for (const std::string& id: xdraft::model::record_ids(folder / "proposals")) {
        try {
            proposals.push_back(xdraft::model::load_proposal(folder, id));
        } catch (const utils::exception::IException&) {
            proposals.push_back({.id = id, .author = {}, .created = {}, .summary = "[unreadable]", .ops = xdraft::model::Value::array()});
        }
    }
    return proposals;
}

xdraft::model::Changeset xdraft::model::accept_proposal(xdraft::model::Workspace& workspace, std::string_view id, std::string_view author)
{
    const xdraft::model::Proposal proposal = xdraft::model::load_proposal(workspace.folder(), id);
    const xdraft::model::Changeset changes = workspace.edit(proposal.ops, std::string(author) + " (from " + proposal.author + ")");

    xdraft::model::remove_record(workspace.folder() / "proposals", id);
    return changes;
}

void xdraft::model::reject_proposal(const std::filesystem::path& folder, std::string_view id) // xstyle: ignore CPP-SINGLE-STATEMENT (the records stay out of the header)
{
    xdraft::model::remove_record(folder / "proposals", id);
}
