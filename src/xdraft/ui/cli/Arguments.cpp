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
##  @file Arguments.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#define _Arguments
#include <utils/utils.hpp>
#include "xdraft/ui/cli/Arguments.hpp"
#include <x/app/cli/completion.hpp>
#include <algorithm>
#include <array>

// Flags followed by a value: their value is never a word of the command
static constexpr std::array<std::string_view, 19> VALUE_FLAGS = {
    "-C", "--project", "-n", "--name", "--packs", "-k", "--kind", "-s", "--summary", "--label", "--depth",
    "--count", "-p", "--port", "--completion", "--module", "--pack", "--github", "--branch",
};

static const char* const DESCRIPTION =
    "Architecture designer: a model of your project in text files, checked, edited here, in a window or by an AI.\n"
    "Commands:\n"
    "  xdraft                              the editor (window, or terminal with --tty / without display)\n"
    "  xdraft web                          the editor in a browser (--port), --lan: phones of the network too\n"
    "                                      (a new one: code, then yes on this terminal; --no-confirm: code only)\n"
    "  xdraft new [folder]                 create <name>.xdraft (--name, --packs a,b)\n"
    "  xdraft tree [module]                modules and elements (--depth, --map)\n"
    "  xdraft show <id>                    one element\n"
    "  xdraft search <text>                elements holding a text (--kind)\n"
    "  xdraft add <id> <kind>              new element (--summary)\n"
    "  xdraft set <id> <key>=<value>...    summary, visibility, tags, kind, field.<name>\n"
    "  xdraft member <id> <declaration>    ex: \"+ load(path: Path): bool\" (--kind, --summary, --delete)\n"
    "  xdraft link <from> <kind> <to>      (--label), unlink the same\n"
    "  xdraft rename <id> <new id>\n"
    "  xdraft remove <id>                  asks first (--yes)\n"
    "  xdraft apply <file|->               operations in JSON\n"
    "  xdraft check                        problems of the model (--map, --scripts), 1 on errors\n"
    "  xdraft trust                        agree to run the script rules as they are now (--forget)\n"
    "  xdraft proposals [accept|reject <id>]\n"
    "  xdraft version [save <label>|diff <id> [id]|restore <id>]\n"
    "  xdraft history                      last edits (--count)\n"
    "  xdraft packs [new|use|drop <name>]  node packs of the project, `new` writes a custom one\n"
    "  xdraft packs [import <file>|export <name> <file>]\n"
    "  xdraft link-project <path>          link the code to scan (--forget)\n"
    "  xdraft scan                         read the linked code into the map\n"
    "  xdraft gaps                         differences between the design and the map\n"
    "  xdraft accept <gap>...              make the design follow the code\n"
    "  xdraft level [none|read|propose|write]   what an AI may do\n"
    "  xdraft mcp                          MCP server on stdio (--http, --port)\n"
    "  xdraft generate <folder>            skeleton files of the design, never over a file (--module, --pack, --dry-run)\n"
    "  xdraft export <format> [file]       json, xml, mermaid, dot, svg, png, tree (--map, --github, --branch)\n"
    "  xdraft paths                        the folders used";

static void setup_parser(utils::arguments::ArgParser& parser)
{
    parser.setDefaultUsage();
    parser.setFlag("project", {"C", "", "project", "XDRAFT_PROJECT"}, {{"folder", true, utils::arguments::defaultTrueParsingHook}}, "The .xdraft folder (default: searched from the current one)");
    parser.setFlag("map", {"m", "", "map", ""}, {}, "The map of the linked code instead of the design");
    parser.setFlag("depth", {"", "", "depth", ""}, {{"levels", true, utils::arguments::defaultSizetParsingHook}}, "Levels of the tree (default: all)");
    parser.setFlag("count", {"", "", "count", ""}, {{"number", true, utils::arguments::defaultSizetParsingHook}}, "Entries of the history (default: 20)");
    parser.setFlag("name", {"n", "", "name", ""}, {{"name", true, utils::arguments::defaultTrueParsingHook}}, "Name of the new project");
    parser.setFlag("packs", {"", "", "packs", ""}, {{"names", true, utils::arguments::defaultTrueParsingHook}}, "Node packs of the new project, separated by ','");
    parser.setFlag("kind", {"k", "", "kind", ""}, {{"kind", true, utils::arguments::defaultTrueParsingHook}}, "Element kind (search), member kind (member)");
    parser.setFlag("summary", {"s", "", "summary", ""}, {{"text", true, utils::arguments::defaultTrueParsingHook}}, "Summary of an element or a member");
    parser.setFlag("label", {"", "", "label", ""}, {{"text", true, utils::arguments::defaultTrueParsingHook}}, "Label of a link");
    parser.setFlag("delete", {"", "", "delete", ""}, {}, "Remove the member");
    parser.setFlag("yes", {"y", "", "yes", ""}, {}, "Don't ask before removing");
    parser.setFlag("force", {"f", "", "force", ""}, {}, "Replace what already exists (packs import)");
    parser.setFlag("scripts", {"", "", "scripts", ""}, {}, "Run the trusted script rules too (check)");
    parser.setFlag("forget", {"", "", "forget", ""}, {}, "Trust no script any more (trust), unlink the code (link-project)");
    parser.setFlag("http", {"", "", "http", ""}, {}, "MCP over HTTP on the loopback, with a token (mcp)");
    parser.setFlag("module", {"", "", "module", ""}, {{"id", true, utils::arguments::defaultTrueParsingHook}}, "Only this module or element (generate)");
    parser.setFlag("pack", {"", "", "pack", ""}, {{"name", true, utils::arguments::defaultTrueParsingHook}}, "Templates of this pack (generate)");
    parser.setFlag("dry-run", {"", "", "dry-run", ""}, {}, "Tell the files without writing them (generate)");
    parser.setFlag("github", {"", "", "github", ""}, {{"destination", true, utils::arguments::defaultTrueParsingHook}}, "Send the export to owner/repository:path (export)");
    parser.setFlag("branch", {"", "", "branch", ""}, {{"name", true, utils::arguments::defaultTrueParsingHook}}, "Branch of GitHub (export)");
    parser.setFlag("lan", {"", "", "lan", ""}, {}, "Open the web editor to the local network, over TLS with a pairing code (web)");
    parser.setFlag("confirm", {"", "", "confirm", ""}, {}, "A device that is not accepted yet also needs a yes on this terminal (web --lan, the default)");
    parser.setFlag("no-confirm", {"", "", "no-confirm", ""}, {}, "The pairing code alone is enough (web --lan)");
    parser.setFlag("port", {"p", "", "port", "XDRAFT_PORT"}, {{"port", true, utils::arguments::defaultSizetParsingHook}}, "Port of the HTTP server (default: any free one, 47600 with --lan)");
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Gui | x::app::CommonFlag::Web
        | x::app::CommonFlag::Json | x::app::CommonFlag::Doctor | x::app::CommonFlag::Completion | x::app::CommonFlag::Version);
}

// A flag starts with '-' and has no space: "- count: int" is the declaration of a private member
static bool is_flag(const std::string& word)
{
    return word.size() > 1 && word.front() == '-' && word[1] != ' ';
}

static void assign(xdraft::cli::Arguments& arguments, const std::string& id, const std::string& value)
{
    if (id == "project") arguments.project = value;
    else if (id == "name") arguments.name = value;
    else if (id == "packs") arguments.packs = value;
    else if (id == "kind") arguments.kind = value;
    else if (id == "summary") arguments.summary = value;
    else if (id == "label") arguments.label = value;
    else if (id == "module") arguments.module = value;
    else if (id == "pack") arguments.pack = value;
    else if (id == "github") arguments.github = value;
    else if (id == "branch") arguments.branch = value;
    else if (id == "dry-run") arguments.dryRun = true;
    else if (id == "lan") arguments.lan = true;
    else if (id == "confirm") arguments.confirm = true;
    else if (id == "no-confirm") arguments.confirm = false;
    else if (id == "depth") arguments.depth = std::stoul(value);
    else if (id == "count") arguments.count = std::stoul(value);
    else if (id == "map") arguments.map = true;
    else if (id == "delete") arguments.deletion = true;
    else if (id == "yes") arguments.yes = true;
    else if (id == "force") arguments.force = true;
    else if (id == "scripts") arguments.scripts = true;
    else if (id == "forget") arguments.forget = true;
    else if (id == "http") arguments.http = true;
    else if (id == "port") {
        const unsigned long port = std::stoul(value);
        if (port > 65535) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "invalid port: " + value);
        arguments.port = static_cast<std::uint16_t>(port);
    }
}

xdraft::cli::Arguments xdraft::cli::parse_arguments(const std::vector<std::string>& argv)
{
    utils::arguments::ArgParser parser("xdraft", DESCRIPTION);
    std::vector<std::string> flags = {argv.empty() ? "xdraft" : argv.front()};
    std::vector<std::string> words;
    xdraft::cli::Arguments arguments;
    bool literal = false; // after "--"

    // The words of the command are anywhere, the parser only sees the flags
    for (std::size_t i = 1; i < argv.size(); ++i) {
        const std::string& word = argv[i];
        const bool value = std::ranges::find(VALUE_FLAGS, flags.back()) != VALUE_FLAGS.end();
        if (!literal && word == "--") literal = true;
        else if (value || (!literal && is_flag(word))) flags.push_back(word);
        else words.push_back(word);
    }
    if (!words.empty()) {
        arguments.command = words.front();
        arguments.targets.assign(words.begin() + 1, words.end());
    }

    setup_parser(parser);
    const utils::arguments::ParsedUsages usages = parser.parse(flags);
    for (const auto &[id, _, values]: usages.front().arguments)
        assign(arguments, id, values.empty() ? "" : values.front());
    arguments.common = x::app::read_common(usages);
    return arguments;
}

std::string xdraft::cli::completion_text(const std::string& shell, const std::vector<std::string>& commands)
{
    utils::arguments::ArgParser parser("xdraft", DESCRIPTION);
    const std::optional<x::app::Shell> named = x::app::shell_named(shell);

    if (!named)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown shell (bash, zsh, fish): " + shell);
    setup_parser(parser);
    return x::app::completion_script(*named, parser, {.program = "xdraft", .commands = commands, .values = {}});
}
