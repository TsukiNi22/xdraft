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
##  @file svg.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/exports/exports.hpp"
#include "xdraft/core/model/layout.hpp"
#include "xdraft/core/view/view.hpp"
#include <x/design/colors.hpp>
#include <x/app/text.hpp>
#include <algorithm>
#include <format>
#include <cmath>

static constexpr double MARGIN = 16.0; // around the picture
static constexpr double HEAD = 11.0; // length of the head of an edge
static constexpr double CHARACTER = 7.2; // width of a character of the monospace font at 12px

static std::string paint(const x::design::Color name)
{
    return x::design::hex(x::design::color(x::design::Scheme::Light, name));
}

static std::string number(const double value)
{
    return std::format("{:.1f}", value);
}

static std::string escaped(std::string_view text)
{
    std::string result;

    for (const char c: text) {
        if (c == '&') result += "&amp;";
        else if (c == '<') result += "&lt;";
        else if (c == '>') result += "&gt;";
        else result += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
    }
    return result;
}

// One line of text cut to `width`, never inside a character
static std::string cut(std::string_view text, const double width)
{
    const std::u32string all = x::app::to_utf32(text);
    const std::size_t room = static_cast<std::size_t>(std::max(width / CHARACTER, 1.0));

    if (all.size() <= room) return std::string(text);
    return x::app::to_utf8(std::u32string_view(all).substr(0, room - 1)) + "…";
}

static std::string text_at(const double x, const double y, std::string_view text, const x::design::Color color,
    std::string_view more = "")
{
    return "<text x=\"" + number(x) + "\" y=\"" + number(y) + "\" fill=\"" + paint(color) + "\"" + std::string(more) + ">"
        + escaped(text) + "</text>\n";
}

static std::string rect(const xdraft::view::Rect& area, const x::design::Color fill, const x::design::Color stroke)
{
    return "<rect x=\"" + number(area.x) + "\" y=\"" + number(area.y) + "\" width=\"" + number(area.width) + "\" height=\""
        + number(area.height) + "\" rx=\"3\" fill=\"" + paint(fill) + "\" stroke=\"" + paint(stroke) + "\"/>\n";
}

static x::design::Color tone_color(std::string_view tone)
{
    if (tone == "accent") return x::design::Color::Accent;
    if (tone == "ok") return x::design::Color::Ok;
    if (tone == "warn") return x::design::Color::Warn;
    if (tone == "normal") return x::design::Color::Text;
    return x::design::Color::Muted;
}

static std::string frame_svg(const xdraft::view::Frame& frame)
{
    const x::design::Color fill = frame.depth % 2 == 0 ? x::design::Color::Sidebar : x::design::Color::Bg;

    return rect(frame.area, fill, x::design::Color::Border)
        + text_at(frame.area.x + 10, frame.area.y + 19, cut(frame.title, frame.area.width - 20), x::design::Color::Muted,
            " font-weight=\"bold\"");
}

static std::string box_svg(const xdraft::view::Box& box)
{
    const xdraft::view::Rect& area = box.area;
    std::string text = rect(area, x::design::Color::Surface, x::design::Color::Border);

    text += "<rect x=\"" + number(area.x + 1.5) + "\" y=\"" + number(area.y + 2) + "\" width=\"3\" height=\""
        + number(area.height - 4) + "\" fill=\"" + paint(tone_color(box.tone)) + "\"/>\n";
    text += text_at(area.x + 10, area.y + 18, cut(box.title, area.width - 18), x::design::Color::Text, " font-weight=\"bold\"");
    text += text_at(area.x + 10, area.y + 35, cut(box.kind, area.width - 18), x::design::Color::Muted);
    if (box.rows.empty()) return text;
    text += "<line x1=\"" + number(area.x + 6) + "\" y1=\"" + number(area.y + NODE_HEADER - 3) + "\" x2=\""
        + number(area.x + area.width - 6) + "\" y2=\"" + number(area.y + NODE_HEADER - 3) + "\" stroke=\""
        + paint(x::design::Color::Line) + "\"/>\n";
    for (std::size_t i = 0; i < box.rows.size(); ++i)
        text += text_at(area.x + 10, area.y + NODE_HEADER + 11 + static_cast<double>(i) * NODE_ROW,
            cut(box.rows[i], area.width - 16), x::design::Color::Text, " font-family=\"monospace\"");
    return text;
}

// The head is drawn as the editors draw it: no marker of SVG, some viewers ignore them
static std::string head_svg(const xdraft::view::Edge& edge, const std::string& color)
{
    const double length = std::hypot(edge.end.x - edge.start.x, edge.end.y - edge.start.y);

    if (edge.head == "none" || length < HEAD) return "";

    const xdraft::view::Point along = {(edge.end.x - edge.start.x) / length, (edge.end.y - edge.start.y) / length};
    const xdraft::view::Point across = {-along.y, along.x};
    const xdraft::view::Point back = {edge.end.x - along.x * HEAD, edge.end.y - along.y * HEAD};
    const auto at = [](const double x, const double y) {return number(x) + "," + number(y) + " ";}; // xstyle: ignore CPP-AUTO (a lambda has no type to write)
    const std::string one = at(back.x + across.x * HEAD / 2, back.y + across.y * HEAD / 2);
    const std::string two = at(back.x - across.x * HEAD / 2, back.y - across.y * HEAD / 2);

    if (edge.head == "triangle")
        return "<polygon points=\"" + at(edge.end.x, edge.end.y) + one + two + "\" fill=\"" + paint(x::design::Color::Surface)
            + "\" stroke=\"" + color + "\"/>\n";
    if (edge.head == "diamond") { // at the source: the one that holds
        const xdraft::view::Point middle = {edge.start.x + along.x * HEAD * 0.75, edge.start.y + along.y * HEAD * 0.75};
        const std::string fill = edge.line == "dashed" ? paint(x::design::Color::Surface) : color;
        return "<polygon points=\"" + at(edge.start.x, edge.start.y) + at(middle.x + across.x * HEAD * 0.4, middle.y + across.y * HEAD * 0.4)
            + at(edge.start.x + along.x * HEAD * 1.5, edge.start.y + along.y * HEAD * 1.5)
            + at(middle.x - across.x * HEAD * 0.4, middle.y - across.y * HEAD * 0.4) + "\" fill=\"" + fill + "\" stroke=\""
            + color + "\"/>\n";
    }
    return "<polyline points=\"" + one + at(edge.end.x, edge.end.y) + two + "\" fill=\"none\" stroke=\"" + color + "\"/>\n";
}

static std::string edge_svg(const xdraft::view::Edge& edge)
{
    const std::string color = paint(edge.inCycle ? x::design::Color::Danger : x::design::Color::Muted);
    std::string text = "<line x1=\"" + number(edge.start.x) + "\" y1=\"" + number(edge.start.y) + "\" x2=\"" + number(edge.end.x)
        + "\" y2=\"" + number(edge.end.y) + "\" stroke=\"" + color + "\" stroke-width=\"" + (edge.inCycle ? "2" : "1.4") + "\""
        + (edge.line == "dashed" ? " stroke-dasharray=\"6 4\"" : "") + "/>\n" + head_svg(edge, color);

    if (!edge.label.empty())
        text += text_at((edge.start.x + edge.end.x) / 2, (edge.start.y + edge.end.y) / 2 - 4, cut(edge.label, 160),
            x::design::Color::Muted, " text-anchor=\"middle\"");
    return text;
}

std::string xdraft::exports::svg_text(const xdraft::exports::Subject& subject)
{
    const xdraft::view::View view = xdraft::view::build_view(subject.elements, subject.positions, subject.packs, {});
    const double width = view.bounds.width + MARGIN * 2;
    const double height = view.bounds.height + MARGIN * 2;
    std::string text = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + number(width) + "\" height=\"" + number(height)
        + "\" viewBox=\"" + number(view.bounds.x - MARGIN) + " " + number(view.bounds.y - MARGIN) + " " + number(width) + " "
        + number(height) + "\" font-family=\"sans-serif\" font-size=\"12\">\n";

    text += "<title>" + escaped(subject.project) + "</title>\n";
    text += "<rect x=\"" + number(view.bounds.x - MARGIN) + "\" y=\"" + number(view.bounds.y - MARGIN) + "\" width=\""
        + number(width) + "\" height=\"" + number(height) + "\" fill=\"" + paint(x::design::Color::Bg) + "\"/>\n";
    for (const xdraft::view::Frame& frame: view.frames)
        text += frame_svg(frame);
    for (const xdraft::view::Edge& edge: view.edges)
        text += edge_svg(edge);
    for (const xdraft::view::Box& box: view.boxes)
        text += box_svg(box);
    return text + "</svg>\n";
}
