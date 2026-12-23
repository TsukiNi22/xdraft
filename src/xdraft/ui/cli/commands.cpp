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
##  @file commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/store.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include <algorithm>
#include <array>

struct Command {
    std::string_view name;
    int (*run)(const xdraft::cli::Session&);
};

static constexpr std::array<Command, 27> COMMANDS = {{
    {"new", xdraft::cli::new_command},
    {"tree", xdraft::cli::tree_command},
    {"show", xdraft::cli::show_command},
    {"search", xdraft::cli::search_command},
    {"add", xdraft::cli::add_command},
    {"set", xdraft::cli::set_command},
    {"member", xdraft::cli::member_command},
    {"link", xdraft::cli::link_command},
    {"unlink", xdraft::cli::link_command},
    {"rename", xdraft::cli::rename_command},
    {"remove", xdraft::cli::remove_command},
    {"apply", xdraft::cli::apply_command},
    {"check", xdraft::cli::check_command},
    {"trust", xdraft::cli::trust_command},
    {"level", xdraft::cli::level_command},
    {"proposals", xdraft::cli::proposals_command},
    {"version", xdraft::cli::version_command},
    {"history", xdraft::cli::history_command},
    {"packs", xdraft::cli::packs_command},
    {"paths", xdraft::cli::paths_command},
    {"mcp", xdraft::cli::mcp_command},
    {"export", xdraft::cli::export_command},
    {"generate", xdraft::cli::generate_command},
    {"link-project", xdraft::cli::link_project_command},
    {"scan", xdraft::cli::scan_command},
    {"gaps", xdraft::cli::gaps_command},
    {"accept", xdraft::cli::accept_command},
}};

std::vector<std::string> xdraft::cli::command_names(void)
{
    std::vector<std::string> names;

    for (const Command& command: COMMANDS)
        names.emplace_back(command.name);
    names.insert(names.end(), {"tty", "gui", "web"}); // run by the application
    return names;
}

int xdraft::cli::run_command(const xdraft::cli::Session& session)
{
    const xdraft::cli::Arguments& arguments = session.arguments;

    if (arguments.common.version) {
        session.output << "xdraft " << XDRAFT_VERSION << std::endl;
        return 0;
    }
    if (!arguments.common.completion.empty()) {
        session.output << xdraft::cli::completion_text(arguments.common.completion, xdraft::cli::command_names());
        return 0;
    }
    if (arguments.common.doctor) return xdraft::cli::doctor_command(session);

    const auto it = std::ranges::find(COMMANDS, std::string_view(arguments.command), &Command::name);
    if (it == COMMANDS.end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "unknown command: " + arguments.command + " (see xdraft --help)");
    return it->run(session);
}

std::filesystem::path xdraft::cli::project_folder(const xdraft::cli::Session& session)
{
    if (session.arguments.project.empty()) return xdraft::model::find_project(session.current);
    return (session.current / session.arguments.project).lexically_normal();
}

xdraft::pack::PackSet xdraft::cli::packs_of(const xdraft::model::Workspace& workspace, std::ostream& errors)
{
    xdraft::pack::PackSet packs(workspace.project().config.packs, xdraft::pack::project_folders(workspace.folder()));

    for (const std::string& problem: packs.problems())
        errors << "warning: " << problem << std::endl;
    return packs;
}

void xdraft::cli::expect_words(const xdraft::cli::Session& session, const std::size_t min, const std::size_t max, std::string_view usage)
{
    const std::size_t count = session.arguments.targets.size();

    if (count < min || count > max)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xdraft " + std::string(usage));
}

bool xdraft::cli::confirmed(const xdraft::cli::Session& session, const std::string& question)
{
    std::string answer;

    if (session.arguments.yes) return true;
    session.errors << question << " [y/N] " << std::flush;
    if (!std::getline(session.input, answer)) return false;
    return answer == "y" || answer == "Y" || answer == "yes";
}
