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
##  @file record_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/proposals.hpp"
#include "xdraft/core/model/versions.hpp"
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/model/diff.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include <x/app/system.hpp>
#include <ctime>

static constexpr std::string_view AUTHOR = "cli";

[[noreturn]] static void usage(std::string_view text)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xdraft " + std::string(text));
}

static void list_of_proposals(const xdraft::cli::Session& session, const xdraft::model::Workspace& workspace)
{
    xdraft::model::Value list = xdraft::model::Value::array();

    for (const xdraft::model::Proposal& proposal: xdraft::model::list_proposals(workspace.folder())) {
        if (session.arguments.common.json)
            list.push_back({{"id", proposal.id}, {"author", proposal.author}, {"created", proposal.created},
                {"summary", proposal.summary}, {"ops", proposal.ops}});
        else session.output << proposal.id << "  " << proposal.author << "  " << proposal.summary
            << " (" << proposal.ops.size() << " operations)" << std::endl;
    }
    if (session.arguments.common.json) xdraft::cli::print_value(session, list);
}

int xdraft::cli::proposals_command(const xdraft::cli::Session& session)
{
    static constexpr std::string_view USAGE = "proposals [show|accept|reject <id>]";
    const std::vector<std::string>& targets = session.arguments.targets;

    xdraft::cli::expect_words(session, 0, 2, USAGE);
    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);

    if (targets.empty() || (targets.size() == 1 && targets.front() == "list")) {
        list_of_proposals(session, workspace);
        return 0;
    }
    if (targets.size() != 2) usage(USAGE);

    const std::string& action = targets.front();
    const std::string& id = targets.at(1);
    if (action == "show") {
        const xdraft::model::Proposal proposal = xdraft::model::load_proposal(workspace.folder(), id);
        session.output << proposal.summary << std::endl << xdraft::model::changes_text(workspace.preview(proposal.ops));
        xdraft::cli::print_value(session, proposal.ops);
    } else if (action == "accept") {
        session.output << xdraft::model::changes_text(xdraft::model::accept_proposal(workspace, id, AUTHOR));
    } else if (action == "reject") {
        xdraft::model::reject_proposal(workspace.folder(), id);
        session.output << "rejected: " << id << std::endl;
    } else usage(USAGE);
    return 0;
}

static void print_differences(const xdraft::cli::Session& session, const xdraft::model::Elements& from, const xdraft::model::Elements& to)
{
    const std::vector<xdraft::model::Difference> differences = xdraft::model::differences(from, to);

    if (session.arguments.common.json) {
        xdraft::cli::print_value(session, xdraft::model::to_value(differences));
        return;
    }
    for (const std::string& line: xdraft::model::diff_lines(differences))
        session.output << line << std::endl;
}

static void list_of_versions(const xdraft::cli::Session& session, const xdraft::model::Workspace& workspace)
{
    xdraft::model::Value list = xdraft::model::Value::array();

    for (const xdraft::model::Version& version: xdraft::model::list_versions(workspace.folder())) {
        if (session.arguments.common.json)
            list.push_back({{"id", version.id}, {"label", version.label}, {"created", version.created}, {"author", version.author}});
        else session.output << version.id << "  " << version.created << "  " << version.author << "  " << version.label << std::endl;
    }
    if (session.arguments.common.json) xdraft::cli::print_value(session, list);
}

int xdraft::cli::version_command(const xdraft::cli::Session& session)
{
    static constexpr std::string_view USAGE = "version [list|save <label>|diff <id> [id]|restore <id>]";
    const std::vector<std::string>& targets = session.arguments.targets;

    xdraft::cli::expect_words(session, 0, 3, USAGE);
    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const std::string action = targets.empty() ? "list" : targets.front();

    if (action == "list" && targets.size() <= 1) {
        list_of_versions(session, workspace);
    } else if (action == "save" && targets.size() == 2) {
        session.output << xdraft::model::save_version(workspace.project(), targets.at(1), AUTHOR) << std::endl;
    } else if (action == "diff" && targets.size() >= 2) {
        const xdraft::model::Version from = xdraft::model::load_version(workspace.project(), targets.at(1));
        if (targets.size() == 2) print_differences(session, from.design, workspace.project().design);
        else print_differences(session, from.design, xdraft::model::load_version(workspace.project(), targets.at(2)).design);
    } else if (action == "restore" && targets.size() == 2) {
        const xdraft::model::Version version = xdraft::model::load_version(workspace.project(), targets.at(1));
        print_differences(session, workspace.project().design, version.design);
        if (!xdraft::cli::confirmed(session, "Restore this version of the design?")) {
            session.errors << "nothing restored" << std::endl;
            return 1;
        }
        // The present design is kept as a version: a restore is never a loss
        const std::string kept = xdraft::model::save_version(workspace.project(), "before restoring " + version.id, AUTHOR);
        (void)workspace.replaceDesign(version.design, AUTHOR);
        session.output << "restored " << version.id << ", the design before is version " << kept << std::endl;
    } else usage(USAGE);
    return 0;
}

int xdraft::cli::history_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 0, 0, "history [--count N] [--json]");

    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const std::vector<xdraft::model::Value> entries = workspace.history(session.arguments.count);

    if (session.arguments.common.json) {
        xdraft::cli::print_value(session, xdraft::model::Value(entries));
        return 0;
    }
    for (const xdraft::model::Value& entry: entries) {
        const std::tm local = x::app::local_time(static_cast<std::time_t>(entry.value("ts", std::int64_t{0}) / 1000));
        char date[32] = "";
        std::string ids;
        (void)std::strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", &local);
        for (const xdraft::model::Value& id: entry.value("elements", xdraft::model::Value::array()))
            ids += " " + (id.is_string() ? id.get<std::string>() : id.dump());
        session.output << date << "  " << entry.value("session", "") << "  " << entry.value("msg", "") << ":" << ids << std::endl;
    }
    return 0;
}
