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
##  @file check_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/check/checks.hpp"
#include "xdraft/core/check/trust.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/ui/cli/commands.hpp"

int xdraft::cli::check_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 0, 0, "check [--map] [--scripts] [--json]");

    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const std::vector<xdraft::check::Finding> findings = xdraft::check::run_checks(workspace.project(),
        xdraft::cli::packs_of(workspace, session.errors), {
            .view = session.arguments.map ? "map" : "design",
            .trustFile = session.trustFile,
            .scripts = session.arguments.scripts,
        });

    if (session.arguments.common.json) xdraft::cli::print_value(session, xdraft::check::to_value(findings));
    else session.output << xdraft::check::findings_text(findings);
    return xdraft::check::count_of(findings, "error") > 0 ? 1 : 0;
}

int xdraft::cli::trust_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 0, 0, "trust [--forget]");

    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const std::vector<std::string> scripts = xdraft::check::script_rules(workspace.project().config);

    if (session.arguments.forget) {
        xdraft::check::forget_scripts(session.trustFile, workspace.folder());
        session.output << "no script of this project is trusted any more" << std::endl;
        return 0;
    }
    if (scripts.empty()) {
        session.output << "no script rule in this project" << std::endl;
        return 0;
    }
    for (const std::string& script: scripts)
        session.errors << (workspace.folder() / script).string() << std::endl;
    if (!xdraft::cli::confirmed(session, "These scripts will run with your rights. Read them first. Trust them?")) {
        session.errors << "nothing trusted" << std::endl;
        return 1;
    }
    for (const std::string& script: xdraft::check::trust_scripts(session.trustFile, workspace.folder(), workspace.project().config))
        session.output << "trusted: " << script << std::endl;
    return 0;
}

int xdraft::cli::level_command(const xdraft::cli::Session& session)
{
    xdraft::cli::expect_words(session, 0, 1, "level [none|read|propose|write]");

    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    if (!session.arguments.targets.empty()) {
        const xdraft::model::McpLevel level = xdraft::model::level_from(session.arguments.targets.front());
        workspace.setSetting("mcp.level", std::string(xdraft::model::level_name(level)));
    }
    session.output << xdraft::model::level_name(workspace.project().config.level) << std::endl;
    return 0;
}
