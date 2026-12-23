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
##  @file view.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/model/layout.hpp"
#include "xdraft/core/check/graph.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/core/view/view.hpp"
#include <functional>
#include <algorithm>
#include <optional>
#include <cmath>
#include <map>
#include <set>

using Areas = std::map<std::string, xdraft::view::Rect, std::less<>>;

static std::size_t depth_of(const std::string& id)
{
    return static_cast<std::size_t>(std::ranges::count(id, '/'));
}

static int rank_of(const std::string& severity)
{
    if (severity == "error") return 3;
    if (severity == "warning") return 2;
    return severity == "info" ? 1 : 0;
}

// Worst severity of the findings about each element
static std::map<std::string, std::string, std::less<>> severities_of(const std::vector<xdraft::check::Finding>& findings)
{
    std::map<std::string, std::string, std::less<>> worst;

    for (const xdraft::check::Finding& finding: findings) {
        std::vector<std::string> ids = finding.others;
        ids.push_back(finding.element);
        for (const std::string& id: ids) {
            std::string& severity = worst[id];
            if (rank_of(finding.severity) > rank_of(severity)) severity = finding.severity;
        }
    }
    return worst;
}

static std::vector<std::string> rows_of(const xdraft::model::Element& element)
{
    std::vector<std::string> rows;

    for (const xdraft::model::Member& member: element.members) {
        if (rows.size() == NODE_ROWS) {
            rows.push_back("... " + std::to_string(element.members.size() - NODE_ROWS) + " more");
            break;
        }
        rows.push_back(xdraft::model::member_text(member));
    }
    return rows;
}

// The rectangle that holds both
static xdraft::view::Rect united(const xdraft::view::Rect& a, const xdraft::view::Rect& b)
{
    const double left = std::min(a.x, b.x);
    const double top = std::min(a.y, b.y);

    return {left, top, std::max(a.x + a.width, b.x + b.width) - left, std::max(a.y + a.height, b.y + b.height) - top};
}

static void add_boxes(xdraft::view::View& view, const xdraft::model::Elements& elements, const xdraft::model::Positions& fixed,
    const xdraft::pack::PackSet& packs)
{
    const xdraft::model::Positions positions = xdraft::model::auto_layout(elements, fixed);

    for (const auto &[id, position]: positions) {
        const xdraft::model::Element& element = elements.at(id);
        const xdraft::pack::NodeType* type = packs.type(element.kind);
        view.boxes.push_back({
            .id = id, .kind = element.kind, .title = xdraft::model::name_of(id),
            .tone = type != nullptr ? type->tone : "warn", .summary = element.summary, .severity = "",
            .rows = rows_of(element),
            .area = {position.x, position.y, NODE_WIDTH, xdraft::model::node_height(element)},
        });
    }
}

// Deepest first: a module holds the frames of its sub modules
static void add_frames(xdraft::view::View& view, const xdraft::model::Elements& elements, const xdraft::model::Positions& fixed,
    const xdraft::pack::PackSet& packs)
{
    std::vector<std::string> modules;
    double floor = 0; // under every box, for the modules that hold nothing
    double right = 0;

    for (const auto &[id, element]: elements)
        if (element.kind == xdraft::model::MODULE_KIND) modules.push_back(id);
    std::ranges::stable_sort(modules, std::greater<>(), depth_of);
    for (const xdraft::view::Box& box: view.boxes)
        floor = std::max(floor, box.area.y + box.area.height + NODE_GAP_Y * 3);

    for (const std::string& id: modules) {
        const xdraft::model::Element& element = elements.at(id);
        const xdraft::pack::NodeType* type = packs.type(element.kind);
        std::optional<xdraft::view::Rect> content;
        for (const xdraft::view::Box& box: view.boxes)
            if (xdraft::model::is_under(box.id, id)) content = content ? united(*content, box.area) : box.area;
        for (const xdraft::view::Frame& frame: view.frames)
            if (xdraft::model::is_under(frame.id, id)) content = content ? united(*content, frame.area) : frame.area;

        xdraft::view::Rect area;
        if (content) {
            area = {content->x - FRAME_PAD, content->y - FRAME_PAD - FRAME_HEADER,
                content->width + FRAME_PAD * 2, content->height + FRAME_PAD * 2 + FRAME_HEADER};
        } else {
            const auto it = fixed.find(id);
            area = it != fixed.end() ? xdraft::view::Rect{it->second.x, it->second.y, NODE_WIDTH, NODE_HEADER}
                : xdraft::view::Rect{right, floor, NODE_WIDTH, NODE_HEADER};
            right = std::max(right, area.x + area.width + NODE_GAP_X);
        }
        view.frames.push_back({
            .id = id, .title = xdraft::model::name_of(id), .tone = type != nullptr ? type->tone : "muted",
            .summary = element.summary, .severity = "", .depth = depth_of(id), .area = area,
        });
    }
    std::ranges::reverse(view.frames);
}

static void add_edges(xdraft::view::View& view, const xdraft::model::Elements& elements, const xdraft::pack::PackSet& packs)
{
    xdraft::check::Adjacency graph;
    Areas areas;

    for (const xdraft::view::Box& box: view.boxes)
        areas[box.id] = box.area;
    for (const xdraft::view::Frame& frame: view.frames)
        areas[frame.id] = frame.area;

    for (const auto &[id, element]: elements) {
        for (const xdraft::model::Link& link: element.links) {
            const auto from = areas.find(id);
            const auto to = areas.find(link.to);
            // A frame already shows what it holds
            if (from == areas.end() || to == areas.end() || xdraft::model::is_under(id, link.to)
                || xdraft::model::is_under(link.to, id)) continue;

            const xdraft::pack::LinkType* type = packs.link(link.kind);
            const xdraft::view::Rect& a = from->second;
            const xdraft::view::Rect& b = to->second;
            xdraft::view::Edge edge{.from = id, .to = link.to, .kind = link.kind, .label = link.label};
            if (type != nullptr) {
                edge.category = type->category;
                edge.line = type->line;
                edge.head = type->head;
            }
            edge.start = xdraft::view::border_of(a, {b.x + b.width / 2, b.y + b.height / 2});
            edge.end = xdraft::view::border_of(b, {a.x + a.width / 2, a.y + a.height / 2});
            if (edge.category == "dependency" || edge.category == "inheritance") {
                graph[id].insert(link.to);
                (void)graph[link.to];
            }
            view.edges.push_back(std::move(edge));
        }
    }

    for (const std::vector<std::string>& cycle: xdraft::check::cycles_of(graph)) {
        const std::set<std::string, std::less<>> ids(cycle.begin(), cycle.end());
        for (xdraft::view::Edge& edge: view.edges)
            if (ids.contains(edge.from) && ids.contains(edge.to)) edge.inCycle = true;
    }
}

xdraft::view::View xdraft::view::build_view(const xdraft::model::Elements& elements, const xdraft::model::Positions& fixed,
    const xdraft::pack::PackSet& packs, const std::vector<xdraft::check::Finding>& findings)
{
    const std::map<std::string, std::string, std::less<>> severities = severities_of(findings);
    std::optional<xdraft::view::Rect> bounds;
    xdraft::view::View view;

    add_boxes(view, elements, fixed, packs);
    add_frames(view, elements, fixed, packs);
    add_edges(view, elements, packs);

    for (xdraft::view::Box& box: view.boxes) {
        const auto it = severities.find(box.id);
        if (it != severities.end()) box.severity = it->second;
        bounds = bounds ? united(*bounds, box.area) : box.area;
    }
    for (xdraft::view::Frame& frame: view.frames) {
        const auto it = severities.find(frame.id);
        if (it != severities.end()) frame.severity = it->second;
        bounds = bounds ? united(*bounds, frame.area) : frame.area;
    }
    view.bounds = bounds.value_or(xdraft::view::Rect{});
    return view;
}

xdraft::model::Positions xdraft::view::moved(const xdraft::view::View& view, std::string_view id, const double dx, const double dy)
{
    const auto box = std::ranges::find(view.boxes, id, &xdraft::view::Box::id);
    xdraft::model::Positions positions;

    if (box != view.boxes.end()) return {{box->id, {box->area.x + dx, box->area.y + dy}}};
    if (std::ranges::find(view.frames, id, &xdraft::view::Frame::id) == view.frames.end()) return positions;

    for (const xdraft::view::Box& content: view.boxes)
        if (xdraft::model::is_under(content.id, id)) positions[content.id] = {content.area.x + dx, content.area.y + dy};
    // Only the frames that hold nothing keep a position of their own, the others follow their content
    for (const xdraft::view::Frame& frame: view.frames)
        if (xdraft::model::is_under(frame.id, id)) positions[frame.id] = {frame.area.x + dx, frame.area.y + dy};
    return positions;
}

xdraft::view::Point xdraft::view::border_of(const xdraft::view::Rect& area, const xdraft::view::Point& to)
{
    const xdraft::view::Point center{area.x + area.width / 2, area.y + area.height / 2};
    const double dx = to.x - center.x;
    const double dy = to.y - center.y;

    if (dx == 0 && dy == 0) return center;
    const double across = dx == 0 ? HUGE_VAL : area.width / 2 / std::abs(dx);
    const double down = dy == 0 ? HUGE_VAL : area.height / 2 / std::abs(dy);
    const double scale = std::min(across, down);
    return {center.x + dx * scale, center.y + dy * scale};
}

static xdraft::model::Value value_of(const xdraft::view::Rect& area)
{
    return {{"x", area.x}, {"y", area.y}, {"width", area.width}, {"height", area.height}};
}

xdraft::model::Value xdraft::view::to_value(const xdraft::view::View& view)
{
    xdraft::model::Value frames = xdraft::model::Value::array();
    xdraft::model::Value boxes = xdraft::model::Value::array();
    xdraft::model::Value edges = xdraft::model::Value::array();

    for (const xdraft::view::Frame& frame: view.frames)
        frames.push_back({{"id", frame.id}, {"title", frame.title}, {"tone", frame.tone}, {"summary", frame.summary},
            {"severity", frame.severity}, {"depth", frame.depth}, {"area", value_of(frame.area)}});
    for (const xdraft::view::Box& box: view.boxes)
        boxes.push_back({{"id", box.id}, {"kind", box.kind}, {"title", box.title}, {"tone", box.tone},
            {"summary", box.summary}, {"severity", box.severity}, {"rows", box.rows}, {"area", value_of(box.area)}});
    for (const xdraft::view::Edge& edge: view.edges)
        edges.push_back({{"from", edge.from}, {"to", edge.to}, {"kind", edge.kind}, {"label", edge.label},
            {"category", edge.category}, {"line", edge.line}, {"head", edge.head}, {"cycle", edge.inCycle},
            {"start", {{"x", edge.start.x}, {"y", edge.start.y}}}, {"end", {{"x", edge.end.x}, {"y", edge.end.y}}}});
    return {{"frames", std::move(frames)}, {"boxes", std::move(boxes)}, {"edges", std::move(edges)},
        {"bounds", value_of(view.bounds)}};
}
