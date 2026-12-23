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
##  @file syntax.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/scan/syntax.hpp"
#include <cctype>

std::string_view xdraft::scan::Node::type(void) const
{
    if (this->empty()) return "";
    return ts_node_type(this->_node);
}

std::string_view xdraft::scan::Node::text(void) const
{
    if (this->empty()) return "";

    const std::uint32_t from = ts_node_start_byte(this->_node);
    const std::uint32_t to = ts_node_end_byte(this->_node);

    if (from > to || to > this->_source.size()) return "";
    return this->_source.substr(from, to - from);
}

std::vector<xdraft::scan::Node> xdraft::scan::Node::children(void) const
{
    std::vector<xdraft::scan::Node> children;

    if (this->empty()) return children;

    const std::uint32_t count = ts_node_named_child_count(this->_node);
    children.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i)
        children.emplace_back(ts_node_named_child(this->_node, i), this->_source);
    return children;
}

xdraft::scan::Node xdraft::scan::Node::field(std::string_view name) const
{
    if (this->empty()) return {};
    return {ts_node_child_by_field_name(this->_node, name.data(), static_cast<std::uint32_t>(name.size())), this->_source};
}

std::vector<xdraft::scan::Node> xdraft::scan::Node::fields(std::string_view name) const
{
    std::vector<xdraft::scan::Node> found;

    if (this->empty()) return found;

    const std::uint32_t count = ts_node_child_count(this->_node);
    for (std::uint32_t i = 0; i < count; ++i) {
        const char* field = ts_node_field_name_for_child(this->_node, i);
        const TSNode child = ts_node_child(this->_node, i);
        if (field != nullptr && name == field && ts_node_is_named(child)) found.emplace_back(child, this->_source);
    }
    return found;
}

xdraft::scan::Node xdraft::scan::Node::first(std::string_view type) const
{
    for (const xdraft::scan::Node& child: this->children())
        if (child.type() == type) return child;
    return {};
}

bool xdraft::scan::Node::has(std::string_view token) const
{
    if (this->empty()) return false;

    const std::uint32_t count = ts_node_child_count(this->_node);
    for (std::uint32_t i = 0; i < count; ++i)
        if (token == ts_node_type(ts_node_child(this->_node, i))) return true;
    return false;
}

// With a list of its own: no recursion on a tree made to be deep
std::vector<xdraft::scan::Node> xdraft::scan::Node::all(std::string_view type) const
{
    std::vector<xdraft::scan::Node> found;
    std::vector<xdraft::scan::Node> waiting = {*this};

    while (!waiting.empty()) {
        const xdraft::scan::Node node = waiting.back();
        waiting.pop_back();
        if (node.type() == type) found.push_back(node);

        const std::vector<xdraft::scan::Node> children = node.children();
        waiting.insert(waiting.end(), children.rbegin(), children.rend());
    }
    return found;
}

std::string xdraft::scan::squeezed(std::string_view text)
{
    std::string result;
    bool blank = false;

    for (const char c: text) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            blank = !result.empty();
            continue;
        }
        if (blank) result += ' ';
        blank = false;
        result += c;
    }
    return result;
}

std::string xdraft::scan::unquoted(std::string_view text)
{
    static constexpr std::string_view QUOTES = "\"'<>`";

    while (!text.empty() && QUOTES.find(text.front()) != std::string_view::npos)
        text.remove_prefix(1);
    while (!text.empty() && QUOTES.find(text.back()) != std::string_view::npos)
        text.remove_suffix(1);
    return std::string(text);
}
