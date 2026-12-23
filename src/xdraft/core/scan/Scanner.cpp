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
##  @file Scanner.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/scan/TreeSitterParser.hpp"
#include "xdraft/core/model/versions.hpp"
#include "xdraft/core/scan/assemble.hpp"
#include "xdraft/core/scan/Scanner.hpp"
#include "xdraft/core/pack/PackSet.hpp"
#include "xdraft/core/model/store.hpp"
#include "xdraft/core/scan/files.hpp"
#include <x/app/paths/files.hpp>
#ifdef XDRAFT_LIBCLANG
    #include "xdraft/core/scan/ClangParser.hpp"
#endif
#include <algorithm>
#include <format>
#include <memory>
#include <map>

static const std::map<std::string, std::string, std::less<>> PACKS_OF_LANGUAGES = {
    {"c", "c"}, {"cpp", "cpp"}, {"python", "python"}, {"rust", "rust"},
    {"javascript", "javascript"}, {"typescript", "javascript"},
};

// The parsers in the order they are asked: the precise one first
static std::vector<std::unique_ptr<xdraft::scan::IParser>> parsers_of(const std::filesystem::path& root)
{
    std::vector<std::unique_ptr<xdraft::scan::IParser>> parsers;

    #ifdef XDRAFT_LIBCLANG
        if (std::unique_ptr<xdraft::scan::ClangParser> clang = xdraft::scan::ClangParser::open(root); clang != nullptr)
            parsers.push_back(std::move(clang));
    #else
        (void)root;
    #endif
    parsers.push_back(std::make_unique<xdraft::scan::TreeSitterParser>());
    return parsers;
}

static std::vector<xdraft::scan::ParsedFile> parse_files(const std::filesystem::path& root,
    const xdraft::scan::Collected& collected, xdraft::scan::Report& report)
{
    const std::vector<std::unique_ptr<xdraft::scan::IParser>> parsers = parsers_of(root);
    std::vector<xdraft::scan::ParsedFile> files;

    for (const xdraft::scan::SourceFile& source: collected.files) {
        const std::string extension = source.path.extension().string();
        const auto parser = std::ranges::find_if(parsers,
            [&extension](const std::unique_ptr<xdraft::scan::IParser>& one) {return one->handles(extension);});
        if (parser == parsers.end()) continue;

        try {
            const std::optional<std::string> content = x::app::read_file(source.path, XDRAFT_SCAN_FILE_LIMIT);
            if (!content.has_value()) continue; // gone since it was listed
            files.push_back((*parser)->parse(source.relative, *content));
            if (!files.back().isComplete) report.partial.push_back(source.relative);
        } catch (const utils::exception::IException& e) {
            report.partial.push_back(source.relative + " (" + e.info() + ")");
        }
    }
    return files;
}

std::filesystem::path xdraft::scan::linked_folder(const xdraft::model::Project& project)
{
    if (project.config.linkPath.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "no project is linked: xdraft link-project <path>");
    return (project.folder / project.config.linkPath).lexically_normal();
}

xdraft::scan::Linked xdraft::scan::link_project(xdraft::model::Workspace& workspace, const std::filesystem::path& target)
{
    std::error_code error;
    const std::filesystem::path folder = std::filesystem::canonical(target, error);

    if (error || !std::filesystem::is_directory(folder, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no such folder: " + target.string());

    const std::filesystem::path self = std::filesystem::canonical(workspace.folder(), error);
    const std::filesystem::path relative = folder.lexically_relative(self);
    const xdraft::scan::Collected collected = xdraft::scan::collect_sources(folder, workspace.project().config.exclude);
    xdraft::scan::Linked linked{.folder = folder, .languages = xdraft::scan::languages_of(collected)};

    std::vector<std::string> wanted;
    for (const std::string& language: linked.languages)
        wanted.push_back(PACKS_OF_LANGUAGES.at(language));
    const bool hasComponents = std::ranges::any_of(collected.files, [](const xdraft::scan::SourceFile& file) {
        return file.path.extension() == ".jsx" || file.path.extension() == ".tsx";
    });
    if (hasComponents) wanted.push_back("react");

    const std::vector<std::string>& before = workspace.project().config.packs;
    const std::vector<std::string> packs = xdraft::pack::enabled_packs(before, wanted,
        xdraft::pack::project_folders(workspace.folder()));
    for (const std::string& pack: packs)
        if (std::ranges::find(before, pack) == before.end()) linked.packs.push_back(pack);

    // relative when it can be: the project may move with what it describes
    workspace.setSetting("link.path", relative.empty() ? folder.generic_string() : relative.generic_string());
    if (!linked.packs.empty()) workspace.setSetting("packs", packs);
    return linked;
}

xdraft::scan::Report xdraft::scan::scan_project(xdraft::model::Workspace& workspace, std::string_view author)
{
    (void)workspace.refresh();

    const std::filesystem::path root = xdraft::scan::linked_folder(workspace.project());
    const xdraft::scan::Collected collected = xdraft::scan::collect_sources(root, workspace.project().config.exclude);
    xdraft::scan::Report report{.files = collected.files.size(), .languages = xdraft::scan::languages_of(collected),
        .skipped = collected.skipped, .isTruncated = collected.isTruncated};
    const std::vector<xdraft::scan::ParsedFile> files = parse_files(root, collected, report);

    const std::vector<std::string> strip = workspace.project().config.strip.empty()
        ? xdraft::scan::guess_strip(collected) : workspace.project().config.strip;
    const xdraft::pack::PackSet packs(workspace.project().config.packs,
        xdraft::pack::project_folders(workspace.folder()));
    const xdraft::scan::Assembled assembled = xdraft::scan::assemble(files, strip, packs);

    report.elements = assembled.elements.size();
    report.unplaced = assembled.unplaced;
    report.cycles = xdraft::scan::include_cycles(files);
    // the map before this scan can be restored
    if (!workspace.project().map.empty() && workspace.project().map != assembled.elements)
        report.version = xdraft::model::save_version(workspace.project(), "before scan", author);
    xdraft::model::write_cycles(workspace.folder(), report.cycles);
    report.changed = workspace.replaceMap(assembled.elements, author).size();
    (void)workspace.refresh();
    return report;
}

std::string xdraft::scan::report_text(const xdraft::scan::Report& report)
{
    std::string languages;

    for (const std::string& language: report.languages)
        languages += (languages.empty() ? "" : ", ") + language;

    std::string text = std::format("{} file(s) read ({}), {} element(s), {} changed\n", report.files,
        languages.empty() ? "no source" : languages, report.elements, report.changed);
    if (!report.version.empty()) text += "the former map is kept as version " + report.version + "\n";
    if (report.unplaced > 0)
        text += std::format("{} declaration(s) left out: no loaded pack has a node for them\n", report.unplaced);
    if (!report.cycles.empty()) text += std::format("{} include cycle(s): see xdraft check --map\n", report.cycles.size());
    for (const std::string& file: report.partial)
        text += "partly understood: " + file + "\n";
    for (const std::string& file: report.skipped)
        text += "too big, not read: " + file + "\n";
    if (report.isTruncated) text += "too many files: the scan is not complete\n";
    return text;
}

xdraft::model::Value xdraft::scan::to_value(const xdraft::scan::Report& report)
{
    return {{"files", report.files}, {"languages", report.languages}, {"elements", report.elements},
        {"changed", report.changed}, {"unplaced", report.unplaced}, {"skipped", report.skipped},
        {"partial", report.partial}, {"cycles", report.cycles}, {"version", report.version},
        {"truncated", report.isTruncated}};
}
