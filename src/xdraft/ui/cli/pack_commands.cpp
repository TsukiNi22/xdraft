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
##  @file pack_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/pack/PackSet.hpp"
#include "xdraft/core/model/store.hpp"
#include "xdraft/core/check/trust.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include <x/app/doctor/Doctor.hpp>
#include <x/app/paths/Paths.hpp>

static void print_pack(const xdraft::cli::Session& session, const xdraft::pack::Pack& pack, xdraft::model::Value& list)
{
    if (session.arguments.common.json)
        list.push_back({{"name", pack.name}, {"title", pack.title}, {"version", pack.version}, {"file", pack.file.string()}});
    else session.output << pack.name << "  " << pack.version << "  " << pack.title << std::endl;
}

// The packs of the project, or every pack of the application outside of one
static void list_of_packs(const xdraft::cli::Session& session)
{
    xdraft::model::Value list = xdraft::model::Value::array();
    bool inProject = true;

    try {
        (void)xdraft::cli::project_folder(session);
    } catch (const utils::exception::IException&) {
        if (!session.arguments.project.empty()) throw; // asked for, not a project
        inProject = false;
    }
    if (inProject) {
        const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
        const xdraft::pack::PackSet packs = xdraft::cli::packs_of(workspace, session.errors);
        for (const xdraft::pack::Pack& pack: packs.packs())
            print_pack(session, pack, list);
    } else {
        for (const std::filesystem::path& folder: xdraft::pack::builtin_folders())
            for (const std::filesystem::path& file: xdraft::pack::pack_files(folder))
                print_pack(session, xdraft::pack::load_pack(file), list);
    }
    if (session.arguments.common.json) xdraft::cli::print_value(session, list);
}

static std::vector<std::filesystem::path> folders_of(const xdraft::model::Workspace& workspace)
{
    return xdraft::pack::project_folders(workspace.folder());
}

// The new list of project.toml, told back
static void set_packs(const xdraft::cli::Session& session, xdraft::model::Workspace& workspace, const std::vector<std::string>& packs)
{
    workspace.setSetting("packs", packs);
    session.output << "packs:";
    for (const std::string& name: packs)
        session.output << " " << name;
    session.output << std::endl;
}

static void change_packs(const xdraft::cli::Session& session)
{
    const std::vector<std::string>& targets = session.arguments.targets;
    xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const std::vector<std::string> current = workspace.project().config.packs;

    if (targets.front() == "use") {
        set_packs(session, workspace,
            xdraft::pack::enabled_packs(current, {targets.begin() + 1, targets.end()}, folders_of(workspace)));
    } else if (targets.front() == "drop") {
        set_packs(session, workspace, xdraft::pack::disabled_pack(current, targets.at(1)));
    } else {
        const std::filesystem::path file = xdraft::pack::create_pack(workspace.folder(), targets.at(1));
        session.output << "created: " << file.string() << std::endl;
        set_packs(session, workspace, xdraft::pack::enabled_packs(current, {targets.at(1)}, folders_of(workspace)));
    }
}

int xdraft::cli::packs_command(const xdraft::cli::Session& session)
{
    static constexpr std::string_view USAGE =
        "packs [list|new <name>|use <name>...|drop <name>|import <file> [--force]|export <name> <file>]";
    static constexpr std::size_t WORDS_LIMIT = 65; // `use` and the packs of one project
    const std::vector<std::string>& targets = session.arguments.targets;

    xdraft::cli::expect_words(session, 0, WORDS_LIMIT, USAGE);
    if (targets.empty() || (targets.size() == 1 && targets.front() == "list")) {
        list_of_packs(session);
    } else if ((targets.front() == "use" && targets.size() > 1)
        || ((targets.front() == "new" || targets.front() == "drop") && targets.size() == 2)) {
        change_packs(session);
    } else if (targets.front() == "import" && targets.size() == 2) {
        const std::string name = xdraft::pack::import_pack(xdraft::cli::project_folder(session),
            session.current / targets.at(1), session.arguments.force);
        session.output << "imported: " << name << " (load it with `xdraft packs use " << name << "`)" << std::endl;
    } else if (targets.front() == "export" && targets.size() == 3) {
        const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
        xdraft::pack::export_pack(xdraft::cli::packs_of(workspace, session.errors), targets.at(1), session.current / targets.at(2));
        session.output << "exported: " << targets.at(2) << std::endl;
    } else {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "usage: xdraft " + std::string(USAGE));
    }
    return 0;
}

int xdraft::cli::paths_command(const xdraft::cli::Session& session)
{
    const x::app::Paths paths("xdraft");
    xdraft::model::Value value = {
        {"config", paths.config().string()},
        {"data", paths.data().string()},
        {"trust", session.trustFile.string()},
        {"packs", xdraft::model::Value::array()},
    };

    xdraft::cli::expect_words(session, 0, 0, "paths [--json]");
    for (const std::filesystem::path& folder: xdraft::pack::builtin_folders())
        value["packs"].push_back(folder.string());
    try {
        value["project"] = xdraft::cli::project_folder(session).string();
    } catch (const utils::exception::IException&) {
        if (!session.arguments.project.empty()) throw;
    }
    if (session.arguments.common.json) {
        xdraft::cli::print_value(session, value);
        return 0;
    }
    for (const auto &[key, entry]: value.items()) {
        if (entry.is_string()) session.output << key << ": " << entry.get<std::string>() << std::endl;
        else
            for (const xdraft::model::Value& item: entry)
                session.output << key << ": " << item.get<std::string>() << std::endl;
    }
    return 0;
}

int xdraft::cli::doctor_command(const xdraft::cli::Session& session)
{
    x::app::Doctor doctor;

    doctor.add("packs", []() -> x::app::CheckResult {
        for (const std::filesystem::path& folder: xdraft::pack::builtin_folders())
            for (const std::filesystem::path& file: xdraft::pack::pack_files(folder))
                if (file.stem() == "base") return {x::app::Health::Ok, file.parent_path().string(), ""};
        return {x::app::Health::Failure, "the packs of the application are not found", "install xdraft, or set XDRAFT_PACKS"};
    });
    doctor.add("python3", []() -> x::app::CheckResult {
        const std::optional<std::filesystem::path> python = x::app::find_program("python3");
        if (python) return {x::app::Health::Ok, python->string(), ""};
        return {x::app::Health::Warning, "not found: script rules cannot run", "install Python 3"};
    });
    doctor.add("project", [&session]() -> x::app::CheckResult {
        try {
            return {x::app::Health::Ok, xdraft::cli::project_folder(session).string(), ""};
        } catch (const utils::exception::IException& e) {
            return {x::app::Health::Warning, e.info(), "xdraft new <folder>"};
        }
    });

    const std::vector<x::app::Finding> findings = doctor.run();
    if (session.arguments.common.json) xdraft::cli::print_value(session, x::app::report_json(findings));
    else session.output << x::app::report_text(findings);
    return x::app::healthy(findings) ? 0 : 1;
}
