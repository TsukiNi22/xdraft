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
##  @file declaration.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/declaration.hpp"
#include <string>
#include <vector>

static std::string_view trimmed(std::string_view text)
{
    const std::size_t start = text.find_first_not_of(" \t");

    if (start == std::string_view::npos) return {};
    return text.substr(start, text.find_last_not_of(" \t") - start + 1);
}

// Position of the first `what` outside of every bracket, npos: none
static std::size_t outside(std::string_view text, const char what, const std::size_t from = 0)
{
    int depth = 0;

    for (std::size_t i = from; i < text.size(); ++i) {
        const char c = text[i];
        if (depth == 0 && c == what) {
            // "::" is a scope, not the separator of a type
            if (what != ':') return i;
            if (i + 1 < text.size() && text[i + 1] == ':') {++i; continue;}
            return i;
        }
        if (c == '<' || c == '(' || c == '[' || c == '{') ++depth;
        else if ((c == '>' && (i == 0 || text[i - 1] != '-')) || c == ')' || c == ']' || c == '}') --depth;
    }
    return std::string_view::npos;
}

static std::vector<xdraft::model::Param> params_of(std::string_view list)
{
    std::vector<xdraft::model::Param> params;

    while (!trimmed(list).empty()) {
        const std::size_t comma = outside(list, ',');
        const std::string_view param = list.substr(0, comma);
        const std::size_t colon = outside(param, ':');
        const std::string_view name = trimmed(param.substr(0, colon));
        const std::string_view type = colon == std::string_view::npos ? std::string_view() : trimmed(param.substr(colon + 1));
        params.push_back({std::string(name), std::string(type)});
        if (comma == std::string_view::npos) break;
        list.remove_prefix(comma + 1);
    }
    return params;
}

// Removes `word` at the end of the text
static bool ends_with_word(std::string_view& text, std::string_view word)
{
    if (!text.ends_with(word) || text.size() <= word.size() || text[text.size() - word.size() - 1] != ' ') return false;
    text = trimmed(text.substr(0, text.size() - word.size()));
    return true;
}

xdraft::model::Member xdraft::model::parse_member(std::string_view declaration)
{
    std::string_view text = trimmed(declaration);
    xdraft::model::Member member;

    // Visibility: a mark followed by a space ("~Store()" is a destructor)
    if (text.size() > 2 && text[1] == ' ' && std::string_view("+-#~").find(text[0]) != std::string_view::npos) {
        member.visibility = text[0] == '-' ? "private" : text[0] == '#' ? "protected" : text[0] == '~' ? "internal" : "public";
        text = trimmed(text.substr(2));
    }
    if (const std::size_t dash = text.find(" - "); dash != std::string_view::npos) {
        member.summary = std::string(trimmed(text.substr(dash + 3)));
        text = trimmed(text.substr(0, dash));
    }
    if (const std::size_t exit = text.find(" exit: "); exit != std::string_view::npos) {
        member.exit = std::string(trimmed(text.substr(exit + 7)));
        text = trimmed(text.substr(0, exit));
    }
    member.isAbstract = ends_with_word(text, "abstract");
    member.isStatic = ends_with_word(text, "static");

    const std::size_t skip = text.starts_with("operator()") ? std::string_view("operator()").size() : 0;
    const std::size_t open = text.find('(', skip);
    const std::size_t colon = outside(text, ':', skip);
    if (open != std::string_view::npos && (colon == std::string_view::npos || open < colon)) {
        const std::size_t close = outside(text, ')', open + 1);
        if (close == std::string_view::npos)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "missing ')' in: " + std::string(declaration));
        member.kind = "method";
        member.name = std::string(trimmed(text.substr(0, open)));
        member.params = params_of(text.substr(open + 1, close - open - 1));
        const std::string_view rest = trimmed(text.substr(close + 1));
        if (!rest.empty()) {
            if (!rest.starts_with(':'))
                throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "expected ':' after ')' in: " + std::string(declaration));
            member.type = std::string(trimmed(rest.substr(1)));
        }
    } else {
        member.name = std::string(trimmed(text.substr(0, colon)));
        if (colon != std::string_view::npos) member.type = std::string(trimmed(text.substr(colon + 1)));
    }
    if (member.name.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "a member needs a name: " + std::string(declaration));
    return member;
}

xdraft::model::Value xdraft::model::member_removal(std::string_view id, std::string_view declaration)
{
    const xdraft::model::Member member = xdraft::model::parse_member(declaration);
    xdraft::model::Value op = {{"op", "member_remove"}, {"id", std::string(id)}, {"name", member.name}};

    // Without parentheses the overloads are not told apart
    if (declaration.find('(') == std::string_view::npos) return op;
    op["params"] = xdraft::model::Value::array();
    for (const xdraft::model::Param& param: member.params)
        op["params"].push_back(param.type);
    return op;
}
