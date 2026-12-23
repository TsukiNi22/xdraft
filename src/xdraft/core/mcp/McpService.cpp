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
##  @file McpService.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/proposals.hpp"
#include "xdraft/core/mcp/McpService.hpp"
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/check/checks.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/scan/gaps.hpp"
#include <x/security/crypto/random.hpp>
#include <x/app/paths/files.hpp>
#include <x/mcp/schema.hpp>
#include <algorithm>

static constexpr std::size_t OUTPUT_LIMIT = 200 * 1024; // bytes of one answer
static constexpr std::string_view AUTHOR = "mcp";

static const char* const INSTRUCTIONS =
    "Architecture model of a software project: modules (folders) and elements (classes, functions...), with "
    "members and links. Read with `outline` first, then `element` or `search`; `packs` lists the element kinds and "
    "link kinds. Change it with operations: {\"op\": \"add|set|member_put|member_remove|link|unlink|rename|remove\", "
    "\"id\": \"module/Name\", ...}. `propose` waits for the user to accept, `apply` writes at once (only when the "
    "project allows it). Run `checks` after a change.";

// Views of the model an AI may read
static const xdraft::model::Elements& view_of(const xdraft::model::Project& project, const xdraft::model::Value& arguments)
{
    const std::string view = arguments.value("view", "design");

    if (view == "design") return project.design;
    if (view == "map") return project.map;
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown view: " + view);
}

static std::string limited(std::string text)
{
    if (text.empty()) return "(nothing)";
    if (text.size() <= OUTPUT_LIMIT) return text;
    text.resize(OUTPUT_LIMIT);
    text.resize(text.rfind('\n') + 1);
    return text + "(cut: ask for a module, or with a smaller depth)";
}

static xdraft::model::Value view_property(void)
{
    return x::mcp::string_property("'design' (default) or 'map', the code found by the scan");
}

std::string xdraft::mcp::http_token(const std::filesystem::path& file)
{
    const std::string known = x::app::read_file(file, 256).value_or("");

    if (known.size() >= 32) return known;
    const std::string token = x::security::random_id(32);
    x::app::write_file(file, token);
    return token;
}

xdraft::pack::PackSet xdraft::mcp::McpService::packs_(void) const
{
    return xdraft::pack::PackSet(this->_workspace.project().config.packs,
        xdraft::pack::project_folders(this->_workspace.folder()));
}

void xdraft::mcp::McpService::add_(const std::string& name, const std::string& description, const xdraft::model::Value& schema,
    const xdraft::model::McpLevel needed, std::function<std::string(const xdraft::model::Value&)> run)
{
    this->_registry.add({
        .name = name,
        .description = description,
        .schema = schema,
        .level = needed == xdraft::model::McpLevel::Read ? x::mcp::Level::Read : x::mcp::Level::Write,
        .handler = [this, needed, run = std::move(run)](const x::mcp::Call& call) {
            const std::lock_guard<std::mutex> lock(this->_lock);
            try {
                (void)this->_workspace.refresh();
                // The list of the tools was made at the start: the level may have changed since
                const xdraft::model::McpLevel level = this->_workspace.project().config.level;
                if (level < needed)
                    return x::mcp::ToolResult::failure("the MCP level of this project is '"
                        + std::string(xdraft::model::level_name(level)) + "'");
                return x::mcp::ToolResult::text(limited(run(call.arguments)));
            } catch (const utils::exception::IException& e) {
                return x::mcp::ToolResult::failure(e.info());
            }
        },
    });
}

void xdraft::mcp::McpService::addReadTools_(void)
{
    constexpr xdraft::model::McpLevel READ = xdraft::model::McpLevel::Read;

    this->add_("outline", "Tree of the modules and elements, one line each",
        x::mcp::object_schema({{"module", x::mcp::string_property("only this module, empty: all")},
            {"depth", x::mcp::integer_property("levels shown, 0: all")}, {"view", view_property()}}),
        READ, [this](const xdraft::model::Value& arguments) {
            return xdraft::model::outline_text(view_of(this->_workspace.project(), arguments), arguments.value("module", ""),
                static_cast<std::size_t>(std::max(arguments.value("depth", 0), 0)));
        });
    this->add_("element", "One element: fields, members, links, what uses it, source",
        x::mcp::object_schema({{"id", x::mcp::string_property("like 'core/Store'")}, {"view", view_property()}}, {"id"}),
        READ, [this](const xdraft::model::Value& arguments) {
            return xdraft::model::element_text(view_of(this->_workspace.project(), arguments), arguments.value("id", ""));
        });
    this->add_("search", "Elements whose id, summary, tags or members hold a text",
        x::mcp::object_schema({{"text", x::mcp::string_property("any case")},
            {"kind", x::mcp::string_property("only this element kind")}, {"view", view_property()}}, {"text"}),
        READ, [this](const xdraft::model::Value& arguments) {
            return xdraft::model::search_text(view_of(this->_workspace.project(), arguments), arguments.value("text", ""),
                arguments.value("kind", ""));
        });
    this->add_("checks", "Problems of the model: cycles, missing methods, layer rules, unknown types...",
        x::mcp::object_schema({{"view", view_property()}}), READ, [this](const xdraft::model::Value& arguments) {
            (void)view_of(this->_workspace.project(), arguments); // the view exists
            return xdraft::check::findings_text(xdraft::check::run_checks(this->_workspace.project(), this->packs_(),
                {.view = arguments.value("view", "design")}));
        });
    this->add_("gaps", "Differences between the design and the map, the code found by the scan",
        x::mcp::object_schema(), READ, [this](const xdraft::model::Value&) -> std::string {
            if (this->_workspace.project().map.empty()) return "no map: nothing was scanned yet";
            const std::vector<xdraft::scan::Gap> gaps = xdraft::scan::gaps_of(this->_workspace.project(), this->packs_());
            return gaps.empty() ? "no gap: the design and the map agree" : xdraft::scan::gaps_text(gaps);
        });
    this->add_("packs", "Element kinds, their member kinds and fields, link kinds", x::mcp::object_schema(),
        READ, [this](const xdraft::model::Value&) {
            const xdraft::pack::PackSet packs = this->packs_();
            std::string text;
            for (const xdraft::pack::NodeType* type: packs.types()) {
                text += "kind " + type->name + ":";
                for (const std::string& member: type->members)
                    text += " " + member;
                for (const xdraft::pack::FieldDef& field: type->fields)
                    text += " field:" + field.name + "(" + field.type + ")";
                text += "\n";
            }
            for (const xdraft::pack::LinkType* link: packs.links())
                text += "link " + link->name + " (" + link->category + ")\n";
            return text;
        });
    this->add_("proposals", "Changes waiting for the user", x::mcp::object_schema(), READ,
        [this](const xdraft::model::Value&) {
            std::string text;
            for (const xdraft::model::Proposal& proposal: xdraft::model::list_proposals(this->_workspace.folder()))
                text += proposal.id + " by " + proposal.author + ": " + proposal.summary + " ("
                    + std::to_string(proposal.ops.size()) + " operations)\n";
            return text;
        });
}

void xdraft::mcp::McpService::addWriteTools_(void)
{
    const xdraft::model::Value ops = x::mcp::array_property(x::mcp::object_property("one operation"),
        "operations, applied as a whole or not at all");

    this->add_("propose", "Propose changes: the user accepts or rejects them",
        x::mcp::object_schema({{"ops", ops}, {"summary", x::mcp::string_property("what and why, one line")}}, {"ops", "summary"}),
        xdraft::model::McpLevel::Propose, [this](const xdraft::model::Value& arguments) {
            return "proposed as " + xdraft::model::add_proposal(this->_workspace, arguments.at("ops"),
                arguments.value("summary", ""), AUTHOR) + ", waiting for the user";
        });
    this->add_("apply", "Write changes in the design at once", x::mcp::object_schema({{"ops", ops}}, {"ops"}),
        xdraft::model::McpLevel::Write, [this](const xdraft::model::Value& arguments) {
            return xdraft::model::changes_text(this->_workspace.edit(arguments.at("ops"), AUTHOR));
        });
}

x::mcp::Policy xdraft::mcp::McpService::policy(void)
{
    const std::lock_guard<std::mutex> lock(this->_lock);
    x::mcp::Policy policy;

    (void)this->_workspace.refresh();
    switch (this->_workspace.project().config.level) {
        case xdraft::model::McpLevel::None:
            policy.denied = {"outline", "element", "search", "checks", "gaps", "packs", "proposals", "propose",
                "apply"};
            break;
        case xdraft::model::McpLevel::Read:
            break; // the reading tools only
        case xdraft::model::McpLevel::Propose:
            policy.granted = x::mcp::Level::Write;
            policy.denied = {"apply"};
            break;
        case xdraft::model::McpLevel::Write:
            policy.granted = x::mcp::Level::Write;
            break;
    }
    return policy;
}

x::mcp::ServerInfo xdraft::mcp::McpService::info(void)
{
    return {.name = "xdraft", .version = XDRAFT_VERSION, .instructions = INSTRUCTIONS};
}

xdraft::mcp::McpService::McpService(std::filesystem::path folder, std::filesystem::path runtime)
: _workspace{std::move(folder), std::move(runtime)}
{
    this->addReadTools_();
    this->addWriteTools_();
}
