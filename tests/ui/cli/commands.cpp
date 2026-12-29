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

#include "xdraft/core/model/proposals.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include "support/Project.hpp"
#include <fstream>
#include <sstream>

// One command line, run in the sandbox of the project
struct Ran {
    int code = 0;
    std::string output;
    std::string errors;
};

static Ran run(const xdraft::test::Project& project, const std::vector<std::string>& words, const std::string& typed = "")
{
    std::vector<std::string> argv = {"xdraft"};
    std::istringstream input(typed);
    std::ostringstream output;
    std::ostringstream errors;

    argv.insert(argv.end(), words.begin(), words.end());
    const xdraft::cli::Arguments arguments = xdraft::cli::parse_arguments(argv);
    const int code = xdraft::cli::run_command({
        .arguments = arguments,
        .input = input,
        .output = output,
        .errors = errors,
        .current = project.sandbox.path(),
        .trustFile = project.sandbox.path("trust.toml"),
        .runtime = project.runtime,
    });
    return {code, output.str(), errors.str()};
}

static bool has(const std::string& text, std::string_view part)
{
    return text.find(part) != std::string::npos;
}

TEST(Commands, ReadTheWordsAroundTheFlags)
{
    const xdraft::cli::Arguments arguments = xdraft::cli::parse_arguments(
        {"xdraft", "member", "--summary", "how many", "A", "- count: int", "--delete"});

    EXPECT_EQ(arguments.command, "member");
    ASSERT_EQ(arguments.targets.size(), 2U);
    EXPECT_EQ(arguments.targets[1], "- count: int");
    EXPECT_EQ(arguments.summary, "how many");
    EXPECT_TRUE(arguments.deletion);
}

TEST(Commands, AskForALocalYesUnlessToldNot)
{
    EXPECT_TRUE(xdraft::cli::parse_arguments({"xdraft", "web", "--lan"}).confirm);
    EXPECT_TRUE(xdraft::cli::parse_arguments({"xdraft", "web", "--lan", "--confirm"}).confirm);
    EXPECT_FALSE(xdraft::cli::parse_arguments({"xdraft", "web", "--lan", "--no-confirm"}).confirm);
}

TEST(Commands, CreateAProject)
{
    const xdraft::test::Project project;
    const Ran created = run(project, {"new", "app", "--packs", "object,functional"});

    EXPECT_EQ(created.code, 0);
    EXPECT_TRUE(std::filesystem::is_regular_file(project.sandbox.path("app") / "app.xdraft" / "project.toml"));
}

TEST(Commands, EditAndReadTheDesign)
{
    const xdraft::test::Project project;

    EXPECT_EQ(run(project, {"add", "core/Store", "class", "--summary", "keeps things"}).code, 0);
    EXPECT_EQ(run(project, {"add", "View", "class"}).code, 0);
    EXPECT_EQ(run(project, {"set", "core/Store", "field.final=true", "tags=a,b"}).code, 0);
    EXPECT_EQ(run(project, {"member", "core/Store", "- count: int"}).code, 0);
    EXPECT_EQ(run(project, {"link", "View", "depends", "core/Store"}).code, 0);
    EXPECT_TRUE(has(run(project, {"tree"}).output, "Store: class"));
    EXPECT_TRUE(has(run(project, {"show", "core/Store"}).output, "count"));
    EXPECT_TRUE(has(run(project, {"search", "things"}).output, "core/Store"));
    EXPECT_EQ(run(project, {"rename", "View", "ui/View"}).code, 0);
    EXPECT_EQ(run(project, {"unlink", "ui/View", "depends", "core/Store"}).code, 0);
    EXPECT_EQ(run(project, {"member", "core/Store", "count", "--delete"}).code, 0);
    EXPECT_TRUE(project.workspace().project().design.at("core/Store").members.empty());
}

TEST(Commands, AskBeforeRemoving)
{
    const xdraft::test::Project project;

    (void)run(project, {"add", "A", "class"});
    EXPECT_EQ(run(project, {"remove", "A"}, "n\n").code, 1);
    EXPECT_TRUE(project.workspace().project().design.contains("A"));
    EXPECT_EQ(run(project, {"remove", "A"}, "y\n").code, 0);
    EXPECT_FALSE(project.workspace().project().design.contains("A"));
}

TEST(Commands, ApplyOperationsFromTheInput)
{
    const xdraft::test::Project project;

    EXPECT_EQ(run(project, {"apply", "-"}, R"([{"op": "add", "id": "A", "kind": "class"}])").code, 0);
    EXPECT_TRUE(project.workspace().project().design.contains("A"));
    EXPECT_CODE(run(project, {"apply", "-"}, "not json"), Parser);
}

TEST(Commands, FailTheCheckOnAnError)
{
    const xdraft::test::Project project;

    (void)run(project, {"add", "A", "class"});
    EXPECT_EQ(run(project, {"check"}).code, 0);
    (void)run(project, {"link", "A", "inherits", "A"});
    const Ran checked = run(project, {"check"});
    EXPECT_EQ(checked.code, 1);
    EXPECT_TRUE(has(checked.output, "inheritance-cycle"));
}

TEST(Commands, SetTheLevelOfTheAi)
{
    const xdraft::test::Project project;

    EXPECT_TRUE(has(run(project, {"level"}).output, "propose"));
    EXPECT_TRUE(has(run(project, {"level", "read"}).output, "read"));
    EXPECT_CODE(run(project, {"level", "all"}), InvalidArgument);
}

TEST(Commands, SaveAndRestoreVersions)
{
    const xdraft::test::Project project;

    (void)run(project, {"add", "A", "class"});
    std::string id = run(project, {"version", "save", "first"}).output;
    id.erase(id.find_last_not_of("\n") + 1);
    (void)run(project, {"add", "B", "class"});
    EXPECT_EQ(run(project, {"version", "restore", id, "--yes"}).code, 0);
    EXPECT_FALSE(project.workspace().project().design.contains("B"));
}

TEST(Commands, RefuseWhatTheyDoNotKnow)
{
    const xdraft::test::Project project;

    EXPECT_CODE(run(project, {"dance"}), InvalidArgument);
    EXPECT_CODE(run(project, {"add", "A"}), InvalidArgument);
    EXPECT_CODE(run(project, {"set", "A", "summary=x"}), InvalidArgument); // no element A
    (void)run(project, {"add", "A", "class"});
    EXPECT_CODE(run(project, {"set", "A", "colour=red"}), InvalidArgument);
    EXPECT_CODE(run(project, {"set", "A", "field.final=yes"}), InvalidArgument);
}

TEST(Commands, AddACustomPack)
{
    const xdraft::test::Project project;

    EXPECT_EQ(run(project, {"packs", "new", "game"}).code, 0);
    EXPECT_EQ(run(project, {"add", "Hero", "game_node"}).code, 0);
    EXPECT_TRUE(has(run(project, {"packs", "drop", "game"}).output, "packs:"));
    EXPECT_CODE(run(project, {"packs", "drop", "game"}), UnknownId);
    EXPECT_TRUE(has(run(project, {"packs", "use", "game"}).output, "game"));
    EXPECT_CODE(run(project, {"packs", "use", "nothing"}), UnknownId);
}

TEST(Commands, ScanAProjectAndAcceptItsGaps)
{
    const xdraft::test::Project project;
    std::filesystem::create_directories(project.sandbox.path("code") / "app");
    std::ofstream(project.sandbox.path("code") / "app" / "models.py", std::ios::binary) << "class Item:\n    pass\n";

    EXPECT_CODE(run(project, {"gaps"}), InvalidAction); // nothing was scanned yet
    EXPECT_TRUE(has(run(project, {"link-project", project.sandbox.path("code").string()}).output, "pack enabled: python"));
    EXPECT_TRUE(has(run(project, {"scan"}).output, "1 file(s)"));
    EXPECT_TRUE(has(run(project, {"gaps"}).output, "not_in_design:app/Item"));
    EXPECT_EQ(run(project, {"accept", "not_in_design:app/Item"}).code, 0);
    EXPECT_TRUE(project.workspace().project().design.contains("app/Item"));
    EXPECT_TRUE(has(run(project, {"gaps"}).output, "no gap"));
    EXPECT_EQ(run(project, {"link-project", "--forget"}).code, 0);
    EXPECT_CODE(run(project, {"scan"}), InvalidAction);
}

TEST(Commands, ExportTheDesign)
{
    const xdraft::test::Project project;

    EXPECT_EQ(run(project, {"add", "core/Store", "class"}).code, 0);
    EXPECT_TRUE(has(run(project, {"export", "tree"}).output, "class Store"));
    EXPECT_EQ(run(project, {"export", "svg", "design.svg"}).code, 0);
    EXPECT_TRUE(std::filesystem::is_regular_file(project.sandbox.path("design.svg")));
    EXPECT_CODE(run(project, {"export", "pdf"}), InvalidArgument);
    EXPECT_CODE(run(project, {"export", "png", "design.png"}), InvalidAction); // no picture without Qt
}

TEST(Commands, GenerateTheSkeleton)
{
    const xdraft::test::Project project({"cpp"});
    const std::filesystem::path header = project.sandbox.path("out") / "include" / "io" / "Reader.hpp";

    EXPECT_EQ(run(project, {"add", "io/Reader", "class"}).code, 0);
    EXPECT_TRUE(has(run(project, {"generate", "out", "--dry-run"}).output, "would write: include/io/Reader.hpp"));
    EXPECT_FALSE(std::filesystem::exists(header));
    EXPECT_EQ(run(project, {"generate", "out"}).code, 0);
    EXPECT_TRUE(std::filesystem::is_regular_file(header));
    EXPECT_TRUE(has(run(project, {"generate", "out"}).output, "kept, already there"));
}
