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
##  @file commands.hpp

File Description:
##  The commands of the command line, on the streams of a session
\**************************************************************/

#ifndef COMMANDS_H
    #define COMMANDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../../core/generate/exports/github.hpp"    // xdraft::exports::Gh
    #include "../../core/model/Workspace.hpp"            // xdraft::model::Workspace, Value
    #include "../../core/view/ViewType.hpp"              // xdraft::view::View
    #include "../../core/pack/PackSet.hpp"               // xdraft::pack::PackSet
    #include "Arguments.hpp"                             // xdraft::cli::Arguments
    #include <string_view>                               // std::string_view
    #include <filesystem>                                // std::filesystem::path
    #include <functional>                                // std::function
    #include <cstddef>                                   // std::size_t
    #include <istream>                                   // std::istream
    #include <ostream>                                   // std::ostream
    #include <string>                                    // std::string
    #include <vector>                                    // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::cli { // namespace start

struct Session {
    const xdraft::cli::Arguments& arguments;
    std::istream& input;
    std::ostream& output;
    std::ostream& errors;
    std::filesystem::path current; // folder the program was called from
    std::filesystem::path trustFile; // of the script rules
    std::filesystem::path runtime; // of the locks, empty: the one of the user
    // PNG of a view, empty: this build has no Qt
    std::function<void(const xdraft::view::View& view, const std::filesystem::path& file)> picture = {};
    xdraft::exports::Gh gh = {}; // empty: the program `gh`
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Exit code of the command. Throws the errors of the model, InvalidArgument for a bad command
int run_command(const xdraft::cli::Session& session);
std::vector<std::string> command_names(void);

/* tools of the commands */
std::filesystem::path project_folder(const xdraft::cli::Session& session); // --project, else searched
inline xdraft::model::Workspace open_workspace(const xdraft::cli::Session& session) {return xdraft::model::Workspace(xdraft::cli::project_folder(session), session.runtime);};
xdraft::pack::PackSet packs_of(const xdraft::model::Workspace& workspace, std::ostream& errors); // missing packs are told
// Throws InvalidArgument with `usage` when the number of words is not in the range
void expect_words(const xdraft::cli::Session& session, const std::size_t min, const std::size_t max, std::string_view usage);
bool confirmed(const xdraft::cli::Session& session, const std::string& question); // --yes, else asked
// JSON, indented. A file name or a summary that is not UTF-8 must not stop the output
inline void print_value(const xdraft::cli::Session& session, const xdraft::model::Value& value) {session.output << value.dump(2, ' ', false, xdraft::model::Value::error_handler_t::replace) << std::endl;};

/* commands */
int new_command(const xdraft::cli::Session& session);
int tree_command(const xdraft::cli::Session& session);
int show_command(const xdraft::cli::Session& session);
int search_command(const xdraft::cli::Session& session);
int add_command(const xdraft::cli::Session& session);
int set_command(const xdraft::cli::Session& session);
int member_command(const xdraft::cli::Session& session);
int link_command(const xdraft::cli::Session& session); // link and unlink
int rename_command(const xdraft::cli::Session& session);
int remove_command(const xdraft::cli::Session& session);
int apply_command(const xdraft::cli::Session& session);
int check_command(const xdraft::cli::Session& session);
int trust_command(const xdraft::cli::Session& session);
int level_command(const xdraft::cli::Session& session);
int proposals_command(const xdraft::cli::Session& session);
int version_command(const xdraft::cli::Session& session);
int history_command(const xdraft::cli::Session& session);
int packs_command(const xdraft::cli::Session& session);
int paths_command(const xdraft::cli::Session& session);
int doctor_command(const xdraft::cli::Session& session);
int mcp_command(const xdraft::cli::Session& session);
int link_project_command(const xdraft::cli::Session& session); // and --forget
int scan_command(const xdraft::cli::Session& session);
int gaps_command(const xdraft::cli::Session& session);
int accept_command(const xdraft::cli::Session& session); // gaps into the design
int export_command(const xdraft::cli::Session& session);
int generate_command(const xdraft::cli::Session& session);

} // namespace end

#endif /* COMMANDS_H */
