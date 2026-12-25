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
##  @file scan_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/scan/Scanner.hpp"
#include "xdraft/core/model/diff.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include "xdraft/core/scan/gaps.hpp"

static constexpr std::string_view AUTHOR = "cli";

// The gaps of the project of the session, throws InvalidAction when nothing was scanned
static std::vector<xdraft::scan::Gap> scanned_gaps(const xdraft::model::Workspace& workspace,
    const xdraft::pack::PackSet& packs)
{
    if (workspace.project().map.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "no map yet: xdraft link-project <path>, then xdraft scan");
    return xdraft::scan::gaps_of(workspace.project(), packs);
}

int xdraft::cli::link_project_command(const xdraft::cli::Session& session)
{
    static constexpr std::string_view USAGE = "link-project <path>|--forget";
    const std::vector<std::string>& targets = session.arguments.targets;

    xdraft::cli::expect_words(session, session.arguments.forget ? 0 : 1, session.arguments.forget ? 0 : 1, USAGE);
    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    if (session.arguments.forget) {
        xdraft::scan::forget_link(workspace);
        session.output << "link forgotten, the map stays" << std::endl;
        return 0;
    }

    const xdraft::scan::Linked linked = xdraft::scan::link_project(workspace, session.current / targets.front());
    if (session.arguments.common.json) {
        xdraft::cli::print_value(session,
            {{"folder", linked.folder.string()}, {"languages", linked.languages}, {"packs", linked.packs}});
        return 0;
    }
    session.output << "linked: " << linked.folder.string() << std::endl;
    for (const std::string& pack: linked.packs)
        session.output << "pack enabled: " << pack << std::endl;
    if (linked.languages.empty()) session.output << "no source of a known language in it" << std::endl;
    else session.output << "next: xdraft scan" << std::endl;
    return 0;
}

int xdraft::cli::scan_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 0, 0, "scan [--json]");

    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::scan::Report report = xdraft::scan::scan_project(workspace, AUTHOR);
    if (session.arguments.common.json) xdraft::cli::print_value(session, xdraft::scan::to_value(report));
    else session.output << xdraft::scan::report_text(report);
    return 0;
}

int xdraft::cli::gaps_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 0, 0, "gaps [--json]");

    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::pack::PackSet packs = xdraft::cli::packs_of(workspace, session.errors);
    const std::vector<xdraft::scan::Gap> gaps = scanned_gaps(workspace, packs);
    if (session.arguments.common.json) xdraft::cli::print_value(session, xdraft::scan::to_value(gaps));
    else session.output << (gaps.empty() ? std::string("no gap: the design and the map agree\n") : xdraft::scan::gaps_text(gaps));
    return 0;
}

int xdraft::cli::accept_command(const xdraft::cli::Session& session)
{
    static constexpr std::size_t GAPS_LIMIT = 4096;
    const std::vector<std::string>& targets = session.arguments.targets;

    xdraft::cli::expect_words(session, 1, GAPS_LIMIT, "accept <gap>... (the ids of xdraft gaps)");
    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::pack::PackSet packs = xdraft::cli::packs_of(workspace, session.errors);
    const xdraft::model::Value ops = xdraft::scan::accept_operations(workspace.project(), packs, targets);
    const std::string changes = xdraft::model::changes_text(workspace.edit(ops, AUTHOR));
    session.output << (changes.empty() ? "nothing changed\n" : changes);
    return 0;
}
