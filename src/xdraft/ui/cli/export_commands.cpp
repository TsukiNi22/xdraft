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
##  @file export_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/generate/exports/exports.hpp"
#include "xdraft/core/generate/exports/github.hpp"
#include "xdraft/core/generate/skeleton.hpp"
#include "xdraft/core/generate/files.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include "xdraft/core/view/view.hpp"
#include <x/app/paths/files.hpp>
#include <x/app/paths/Paths.hpp>

static xdraft::exports::Format asked_format(const std::string& name)
{
    const std::optional<xdraft::exports::Format> format = xdraft::exports::format_of(name);
    std::string names;

    if (format) return *format;
    for (const xdraft::exports::FormatInfo& info: xdraft::exports::formats())
        names += (names.empty() ? "" : ", ") + std::string(info.name);
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
        "unknown format: " + name + " (" + names + ")");
}

static void draw(const xdraft::cli::Session& session, const xdraft::exports::Subject& subject,
    const std::filesystem::path& file)
{
    if (!session.picture)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "this build draws no PNG (no Qt): export svg instead");
    session.picture(xdraft::view::build_view(subject.elements, subject.positions, subject.packs, {}), file);
}

// The bytes of an export, a picture through a temporary file
static std::string content_of(const xdraft::cli::Session& session, const xdraft::exports::Subject& subject,
    const xdraft::exports::Format format)
{
    if (format != xdraft::exports::Format::Png) return xdraft::exports::text_of(subject, format);

    const std::filesystem::path file = x::app::Paths("xdraft").data() / "export.png";
    std::filesystem::create_directories(file.parent_path());
    draw(session, subject, file);

    const std::optional<std::string> content = x::app::read_file(file);
    std::error_code error;
    std::filesystem::remove(file, error);
    if (!content) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "can't read " + file.string());
    return *content;
}

static int to_github(const xdraft::cli::Session& session, const xdraft::exports::Subject& subject,
    const xdraft::exports::Format format)
{
    const xdraft::exports::Destination destination = xdraft::exports::destination_of(session.arguments.github,
        session.arguments.branch);
    const std::string content = content_of(session, subject, format);
    const xdraft::exports::Gh gh = session.gh ? session.gh : xdraft::exports::default_gh();
    const std::optional<std::string> version = xdraft::exports::remote_version(destination, gh);
    const std::string question = "Send " + std::to_string(content.size()) + " bytes to " + destination.repository + ":"
        + destination.path + " on GitHub" + (version ? ", replacing the file there" : "")
        + "? The design may describe private code.";

    if (!xdraft::cli::confirmed(session, question)) return 1;
    xdraft::exports::upload(destination, content, version, gh);
    session.output << "sent: " << destination.repository << ":" << destination.path << std::endl;
    return 0;
}

static int to_file(const xdraft::cli::Session& session, const xdraft::model::Project& project,
    const xdraft::exports::Subject& subject, const xdraft::exports::Format format, const std::filesystem::path& file)
{
    xdraft::generate::check_output_folder(project, file.parent_path());
    if (std::filesystem::exists(file) && !xdraft::cli::confirmed(session, file.string() + " exists: replace it?")) return 1;

    if (format == xdraft::exports::Format::Png) draw(session, subject, file);
    else x::app::write_file(file, xdraft::exports::text_of(subject, format), x::app::Access::Shared);
    session.output << "written: " << file.string() << std::endl;
    return 0;
}

int xdraft::cli::export_command(const xdraft::cli::Session& session)
{
    static constexpr std::string_view USAGE = "export <format> [file] [--map] [--github owner/repository:path [--branch name]]";
    const std::vector<std::string>& targets = session.arguments.targets;
    const bool github = !session.arguments.github.empty();

    xdraft::cli::expect_words(session, 1, github ? 1 : 2, USAGE);
    const xdraft::exports::Format format = asked_format(targets.front());
    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::model::Project& project = workspace.project();
    const xdraft::pack::PackSet packs = xdraft::cli::packs_of(workspace, session.errors);
    const xdraft::exports::Subject subject = xdraft::exports::subject_of(project, packs, session.arguments.map);

    if (github) return to_github(session, subject, format);
    if (targets.size() == 2) return to_file(session, project, subject, format, session.current / targets[1]);
    if (format == xdraft::exports::Format::Png)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a PNG needs a file: " + std::string(USAGE));
    session.output << xdraft::exports::text_of(subject, format);
    return 0;
}

int xdraft::cli::generate_command(const xdraft::cli::Session& session)
{
    static constexpr std::string_view USAGE = "generate <folder> [--module id] [--pack name] [--dry-run]";

    xdraft::cli::expect_words(session, 1, 1, USAGE);
    const xdraft::model::Workspace workspace = xdraft::cli::open_workspace(session);
    const xdraft::pack::PackSet packs = xdraft::cli::packs_of(workspace, session.errors);
    const std::filesystem::path folder = (session.current / session.arguments.targets.front()).lexically_normal();
    const xdraft::generate::Skeleton skeleton = xdraft::generate::make_skeleton(workspace.project(), packs,
        {.module = session.arguments.module, .pack = session.arguments.pack});

    for (const std::string& note: skeleton.notes)
        session.errors << "note: " << note << std::endl;
    xdraft::generate::check_output_folder(workspace.project(), folder);

    xdraft::generate::Written result;
    if (session.arguments.dryRun)
        for (const xdraft::generate::GeneratedFile& file: skeleton.files)
            result.written.push_back(file.path);
    else result = xdraft::generate::write_new(skeleton.files, folder);

    if (session.arguments.common.json) {
        xdraft::cli::print_value(session, {{"folder", folder.string()}, {"dryRun", session.arguments.dryRun},
            {"written", result.written}, {"kept", result.kept}, {"refused", result.refused}, {"notes", skeleton.notes}});
    } else {
        for (const std::string& path: result.written)
            session.output << (session.arguments.dryRun ? "would write: " : "written: ") << path << std::endl;
        for (const std::string& path: result.kept)
            session.output << "kept, already there: " << path << std::endl;
        for (const std::string& path: result.refused)
            session.output << "refused, a link or a file is in the way: " << path << std::endl;
        if (skeleton.files.empty()) session.output << "nothing to generate" << std::endl;
    }
    return result.refused.empty() ? 0 : 1;
}
