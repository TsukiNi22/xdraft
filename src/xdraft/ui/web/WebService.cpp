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
##  @file WebService.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/generate/exports/exports.hpp"
#include "xdraft/core/model/declaration.hpp"
#include "xdraft/core/model/outline.hpp"
#include "xdraft/ui/web/WebService.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/view/tree.hpp"
#include "xdraft/core/view/view.hpp"
#include "xdraft/ui/actions.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <string>
#include <vector>

static constexpr std::string_view AUTHOR = "web";
static constexpr std::size_t ANSWERS_KEPT = 64; // a lost answer is asked again at once

static std::string text(const xdraft::model::Value& request, const char* key)
{
    return xdraft::model::text_of(request, key, "request");
}

static const xdraft::model::Value& value_at(const xdraft::model::Value& request, const char* key)
{
    const auto it = request.find(key);

    if (it == request.end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            std::string("the request has no '") + key + "'");
    return *it;
}

xdraft::web::WebService::WebService(const std::filesystem::path& folder, const std::filesystem::path& trustFile,
    const std::filesystem::path& settingsFile, const std::filesystem::path& runtime)
: _board{folder, trustFile, std::string(AUTHOR), runtime}, _settings{settingsFile}
{
    try {
        (void)this->_settings.load();
    } catch (const utils::exception::IException& e) {
        std::cerr << e.formated() << std::endl; // the file is kept as it is: nothing is saved over it
    }
}

xdraft::model::Value xdraft::web::WebService::findings_(void) const
{
    xdraft::model::Value list = xdraft::model::Value::array();

    for (const xdraft::check::Finding& finding: this->_board.findings())
        list.push_back({{"severity", finding.severity}, {"code", finding.code}, {"element", finding.element}, {"message", finding.message}});
    for (const std::string& problem: this->_board.packs().problems())
        list.push_back({{"severity", "warning"}, {"code", ""}, {"element", ""}, {"message", problem}});
    return list;
}

xdraft::model::Value xdraft::web::WebService::proposals_(void)
{
    xdraft::model::Value list = xdraft::model::Value::array();

    for (const xdraft::model::Proposal& proposal: this->_board.proposals())
        list.push_back({{"id", proposal.id}, {"author", proposal.author}, {"created", proposal.created},
            {"summary", proposal.summary}, {"changes", this->_board.describe(proposal)}});
    return list;
}

xdraft::model::Value xdraft::web::WebService::gaps_(void) const
{
    xdraft::model::Value list = xdraft::model::Value::array();

    for (const xdraft::scan::Gap& gap: this->_board.gaps())
        list.push_back({{"id", xdraft::scan::id_of(gap)}, {"code", gap.code}, {"element", gap.element}, {"message", gap.message}});
    return list;
}

xdraft::model::Value xdraft::web::WebService::scan_(void)
{
    const xdraft::scan::Report report = this->_board.scan();

    ++this->_revision;
    return {{"text", xdraft::scan::report_text(report)}};
}

xdraft::model::Value xdraft::web::WebService::acceptGaps_(const xdraft::model::Value& ids)
{
    if (!ids.is_array() || !std::ranges::all_of(ids, [](const xdraft::model::Value& id) {return id.is_string();}))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "ids: a list of gaps");

    const std::size_t count = this->_board.acceptGaps(ids.get<std::vector<std::string>>()).size();

    ++this->_revision;
    return {{"changed", count != 0}};
}

xdraft::model::Value xdraft::web::WebService::types_(void) const
{
    xdraft::model::Value nodes = xdraft::model::Value::array();
    xdraft::model::Value links = xdraft::model::Value::array();

    for (const xdraft::pack::NodeType* type: this->_board.packs().types())
        nodes.push_back({{"name", type->name}, {"title", type->title.empty() ? type->name : type->title}});
    for (const xdraft::pack::LinkType* link: this->_board.packs().links())
        links.push_back({{"name", link->name}, {"title", link->title.empty() ? link->name : link->title}});
    return {{"nodes", std::move(nodes)}, {"links", std::move(links)}};
}

xdraft::model::Value xdraft::web::WebService::setup(void) const
{
    xdraft::model::Value actions = xdraft::model::Value::array();

    for (const std::string_view id: xdraft::ui::action_ids())
        actions.push_back({{"id", id}, {"label", xdraft::ui::label_of(id)}, {"keys", xdraft::ui::keys_of(id, xdraft::ui::Front::Web)}});
    xdraft::model::Value formats = xdraft::model::Value::array();

    for (const xdraft::exports::FormatInfo& info: xdraft::exports::formats())
        if (info.format != xdraft::exports::Format::Png) formats.push_back(info.name); // a picture needs Qt
    return {{"actions", std::move(actions)}, {"theme", this->_settings.get("theme", "system")}, {"formats", std::move(formats)}};
}

xdraft::model::Value xdraft::web::WebService::state(const std::uint64_t since)
{
    if (this->_board.refresh()) ++this->_revision;
    if (since == this->_revision) return {{"revision", this->_revision}};

    xdraft::model::Value tree = xdraft::model::Value::array();

    for (const xdraft::view::TreeLine& line: xdraft::view::tree_lines(this->_board.elements()))
        tree.push_back({{"id", line.id}, {"name", line.name}, {"kind", line.kind}, {"depth", line.depth}});
    return {
        {"revision", this->_revision},
        {"name", this->_board.project().config.name},
        {"map", this->_board.map()},
        {"canUndo", this->_board.canUndo()},
        {"canRedo", this->_board.canRedo()},
        {"tree", std::move(tree)},
        {"view", xdraft::view::to_value(this->_board.view())},
        {"findings", this->findings_()},
        {"proposals", this->proposals_()},
        {"gaps", this->gaps_()},
        {"types", this->types_()},
    };
}

// What the panel of an element and the dialogs on it need
xdraft::model::Value xdraft::web::WebService::element_(const std::string& id) const
{
    const auto it = this->_board.elements().find(id);

    if (it == this->_board.elements().end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no element " + id);

    xdraft::model::Value members = xdraft::model::Value::array();
    xdraft::model::Value links = xdraft::model::Value::array();

    for (const xdraft::model::Member& member: it->second.members) {
        xdraft::model::Value params = xdraft::model::Value::array();
        for (const xdraft::model::Param& param: member.params)
            params.push_back(param.type);
        members.push_back({{"text", xdraft::model::member_text(member)}, {"name", member.name}, {"params", std::move(params)}});
    }
    for (const xdraft::model::Link& link: it->second.links)
        links.push_back(xdraft::model::to_value(link));
    return {{"details", xdraft::model::element_text(this->_board.elements(), id)}, {"summary", it->second.summary},
        {"members", std::move(members)}, {"links", std::move(links)}};
}

xdraft::model::Value xdraft::web::WebService::search_(const std::string& wanted) const
{
    xdraft::model::Value ids = xdraft::model::Value::array();

    for (const auto &[id, element]: this->_board.elements())
        if (xdraft::model::matches_text(element, wanted)) ids.push_back(id);
    return {{"ids", std::move(ids)}};
}

xdraft::model::Value xdraft::web::WebService::history_(const bool redo)
{
    const bool done = redo ? this->_board.redo() : this->_board.undo();

    ++this->_revision;
    return {{"done", done}};
}

xdraft::model::Value xdraft::web::WebService::edit_(const xdraft::model::Value& ops, const xdraft::model::Positions& placed)
{
    const std::size_t count = this->_board.edit(ops, placed).size();

    ++this->_revision;
    return {{"changed", count != 0}};
}

xdraft::model::Value xdraft::web::WebService::theme_(const std::string& mode)
{
    if (mode != "light" && mode != "dark" && mode != "system")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "theme: light, dark or system");
    this->_settings.set("theme", mode);
    this->_settings.save();
    return xdraft::model::Value::object();
}

xdraft::model::Value xdraft::web::WebService::export_(const std::string& format) const
{
    const std::optional<xdraft::exports::Format> asked = xdraft::exports::format_of(format);

    if (!asked || *asked == xdraft::exports::Format::Png)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no export to download: " + format);

    const xdraft::model::Project& project = this->_board.project();
    const xdraft::exports::FormatInfo& info = xdraft::exports::formats()[static_cast<std::size_t>(*asked)];
    const std::string name = project.config.name + (this->_board.map() ? "-map." : ".") + std::string(info.extension);

    return {{"name", name}, {"text", xdraft::exports::text_of(xdraft::exports::subject_of(project, this->_board.packs(),
        this->_board.map()), *asked)}};
}

void xdraft::web::WebService::unchanged_(const xdraft::model::Value& request)
{
    const auto was = request.find("was");

    if (was == request.end()) return;
    if (this->_board.refresh()) ++this->_revision;

    const std::string id = text(*was, "id");
    const auto it = this->_board.elements().find(id);
    bool same = it != this->_board.elements().end();

    if (same && was->contains("summary")) same = it->second.summary == text(*was, "summary");
    if (same && was->contains("member")) {
        const std::string member = text(*was, "member");
        same = std::ranges::any_of(it->second.members, [&](const xdraft::model::Member& m) {return xdraft::model::member_text(m) == member;});
    }
    if (!same)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            id + " was changed by someone else meanwhile: nothing was saved");
}

// A member written again under another name or parameters takes the place of the old one
xdraft::model::Value xdraft::web::WebService::member_(const xdraft::model::Value& request)
{
    const std::string id = text(request, "id");
    const xdraft::model::Member member = xdraft::model::parse_member(text(request, "declaration"));
    const xdraft::model::Value put = {{"op", "member_put"}, {"id", id}, {"member", xdraft::model::to_value(member)}};
    const auto old = request.find("replaces");

    if (old == request.end()) return this->edit_(put);

    const xdraft::model::Value remove = {{"op", "member_remove"}, {"id", id}, {"name", value_at(*old, "name")},
        {"params", value_at(*old, "params")}};
    return this->edit_(xdraft::model::Value::array({remove, put}));
}

xdraft::model::Value xdraft::web::WebService::move_(const xdraft::model::Value& request)
{
    const auto many = request.find("ids");
    const std::vector<std::string> ids = many != request.end() ? many->get<std::vector<std::string>>()
        : std::vector<std::string>{text(request, "id")};

    this->_board.moveAll(ids, value_at(request, "dx").get<double>(), value_at(request, "dy").get<double>());
    ++this->_revision;
    return xdraft::model::Value::object();
}

xdraft::model::Value xdraft::web::WebService::apply_(const std::string& action, const xdraft::model::Value& request)
{
    if (action == "element") return this->element_(text(request, "id"));
    if (action == "search") return this->search_(text(request, "text"));
    if (action == "edit") {
        const auto at = request.find("at"); // where a new element was asked for
        xdraft::model::Positions placed;
        if (at != request.end())
            placed.emplace(text(*at, "id"), xdraft::model::Position{value_at(*at, "x").get<double>(), value_at(*at, "y").get<double>()});
        return this->edit_(value_at(request, "ops"), placed);
    }
    if (action == "undo" || action == "redo") return this->history_(action == "redo");
    if (action == "preview")
        return {{"text", xdraft::model::changes_text(this->_board.preview(value_at(request, "ops")))}};
    if (action == "member") return this->member_(request);
    if (action == "theme") return this->theme_(text(request, "mode"));
    if (action == "export") return this->export_(text(request, "format"));
    if (action == "scan") return this->scan_();
    if (action == "accept-gaps") return this->acceptGaps_(value_at(request, "ids"));
    if (action == "move") return this->move_(request);

    // What follows changes what is shown
    if (action == "map") this->_board.setMap(value_at(request, "map").get<bool>());
    else if (action == "accept") (void)this->_board.accept(text(request, "id"));
    else if (action == "reject") this->_board.reject(text(request, "id"));
    else throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown action: " + action);
    ++this->_revision;
    return xdraft::model::Value::object();
}

xdraft::model::Value xdraft::web::WebService::act(const xdraft::model::Value& request)
{
    const std::string action = text(request, "action");
    const std::string key = text(request, "request");

    if (!key.empty()) {
        const auto done = std::ranges::find(this->_answered, key, &std::pair<std::string, xdraft::model::Value>::first);
        if (done != this->_answered.end()) return done->second;
    }
    this->unchanged_(request);

    xdraft::model::Value answer = this->apply_(action, request);
    if (!key.empty()) {
        this->_answered.emplace_back(key, answer);
        if (this->_answered.size() > ANSWERS_KEPT) this->_answered.pop_front();
    }
    return answer;
}
