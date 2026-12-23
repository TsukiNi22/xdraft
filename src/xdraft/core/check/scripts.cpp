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
##  @file scripts.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/check/passes.hpp"
#include "xdraft/core/check/trust.hpp"
#include "xdraft/core/model/codec.hpp"
#include <x/security/crypto/random.hpp>
#include <x/app/process/Command.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/paths/Paths.hpp>
#include <system_error>
#include <chrono>

using Findings = std::vector<xdraft::check::Finding>;

static constexpr std::chrono::seconds SCRIPT_TIMEOUT{30};
static constexpr std::size_t SCRIPT_OUTPUT = 4 * 1024 * 1024;

#ifdef _WIN32
    static constexpr const char* PYTHON = "python";
#else
    static constexpr const char* PYTHON = "python3";
#endif

static void failed(Findings& findings, const xdraft::model::Rule& rule, const std::string& what)
{
    findings.push_back({"error", "script", "", "rule " + rule.id + ": " + what, {}});
}

static void read_output(Findings& findings, const xdraft::model::Rule& rule, const std::string& output)
{
    const xdraft::model::Value result = xdraft::model::Value::parse(output, nullptr, false);

    if (!result.is_array()) {
        failed(findings, rule, "its output is not a JSON array");
        return;
    }
    for (const xdraft::model::Value& entry: result) {
        if (!entry.is_object() || !entry.contains("message") || !entry.at("message").is_string()) {
            failed(findings, rule, "an entry has no 'message'");
            return;
        }
        std::string severity = entry.contains("severity") && entry.at("severity").is_string()
            ? entry.at("severity").get<std::string>() : rule.severity;
        if (severity != "error" && severity != "warning" && severity != "info") severity = rule.severity;
        findings.push_back({severity, "script",
            entry.contains("element") && entry.at("element").is_string() ? entry.at("element").get<std::string>() : "",
            entry.at("message").get<std::string>() + " [rule " + rule.id + "]", {}});
    }
}

static void run_script(Findings& findings, const xdraft::model::Rule& rule, const std::filesystem::path& script,
    const std::filesystem::path& model)
{
    // -I: nothing of the folder or of the environment is imported by the interpreter
    const x::app::CommandResult result = x::app::run_command(PYTHON, {"-I", script.string(), model.string()},
        {.timeout = SCRIPT_TIMEOUT, .limit = SCRIPT_OUTPUT, .errors = x::app::ErrorOutput::Dropped});

    if (result.timedOut) failed(findings, rule, "it ran for too long");
    else if (result.code != 0) failed(findings, rule, "it failed with the code " + std::to_string(result.code));
    else if (result.truncated) failed(findings, rule, "its output is too large");
    else read_output(findings, rule, result.output);
}

void xdraft::check::check_scripts(const xdraft::check::Context& context, const std::filesystem::path& project,
    const xdraft::check::Options& options, Findings& findings)
{
    const std::filesystem::path runtime = x::app::Paths("xdraft").runtime();
    std::error_code error;

    if (!options.scripts) return;
    for (const xdraft::model::Rule& rule: context.config().rules) {
        if (rule.kind != "script") continue;
        const std::optional<std::filesystem::path> script = xdraft::check::script_file(project, rule.script);
        if (!script) {
            failed(findings, rule, "no such script in the project folder: " + rule.script);
            continue;
        }
        if (options.trustFile.empty()
            || !xdraft::check::is_trusted(options.trustFile, project, rule.script, xdraft::check::hash_of(*script))) {
            findings.push_back({"info", "script", "",
                "rule " + rule.id + " not run: the script is not trusted (read it, then `xdraft trust`)", {}});
            continue;
        }

        // A copy of the model, only readable by the user, for the time of the run
        const std::filesystem::path model = runtime / ("model-" + x::security::random_id() + ".json");
        x::app::make_private_folder(runtime);
        x::app::write_file(model, xdraft::model::to_value(context.elements()).dump());
        run_script(findings, rule, *script, model);
        (void)std::filesystem::remove(model, error);
    }
}
