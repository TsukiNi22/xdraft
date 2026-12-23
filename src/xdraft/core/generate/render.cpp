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
##  @file render.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/generate/render.hpp"
#include <algorithm>
#include <optional>
#include <cctype>
#include <vector>

static constexpr std::size_t DEPTH_LIMIT = 32; // of blocks in blocks
static constexpr std::size_t STEP_LIMIT = 200000; // pieces rendered: a template of a pack is not trusted

struct Tag {
    std::size_t begin = 0;
    std::size_t end = 0; // after "}}"
    char mode = ' '; // '#', '^', '/' or ' ' for a value
    std::string key;
};

struct Piece {
    char mode = 't'; // 't' text, ' ' value, '#' block, '^' inverted block
    std::string text; // the text, or the key
    std::vector<Piece> children;
};

struct Output {
    std::string text;
    std::size_t steps = 0;
    std::string where;
};

// "{{key}}", "{{#key}}", "{{^key}}" or "{{/key}}" at `at`, nullopt: plain text
static std::optional<Tag> tag_at(std::string_view text, const std::size_t at)
{
    Tag tag{.begin = at, .key = ""};
    std::size_t i = at + 2;

    if (!text.substr(at).starts_with("{{") || i >= text.size()) return std::nullopt;
    if (text[i] == '#' || text[i] == '^' || text[i] == '/') tag.mode = text[i++];
    for (; i < text.size() && (std::isalnum(static_cast<unsigned char>(text[i])) || text[i] == '_' || text[i] == '-'); ++i)
        tag.key += text[i];
    if (tag.key.empty() || !text.substr(i).starts_with("}}")) return std::nullopt;
    tag.end = i + 2;
    return tag;
}

static std::string_view trimmed(std::string_view line)
{
    static constexpr std::string_view SPACES = " \t\r\n";
    const std::size_t first = line.find_first_not_of(SPACES);

    if (first == std::string_view::npos) return "";
    return line.substr(first, line.find_last_not_of(SPACES) - first + 1);
}

// Adds a tag or a text to the block open, opens and closes the blocks
static void add_tag(std::vector<std::vector<Piece>*>& open, std::vector<std::string>& keys, const Tag& tag, const Output& out)
{
    if (tag.mode == '/') {
        if (keys.empty() || keys.back() != tag.key)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser,
                out.where + ": {{/" + tag.key + "}} closes no block");
        keys.pop_back();
        open.pop_back();
        return;
    }
    open.back()->push_back({.mode = tag.mode, .text = tag.key, .children = {}});
    if (tag.mode == ' ') return;
    if (keys.size() >= DEPTH_LIMIT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::OutOfBounds, out.where + ": too many blocks in blocks");
    keys.push_back(tag.key);
    open.push_back(&open.back()->back().children);
}

static void add_line(std::vector<std::vector<Piece>*>& open, std::vector<std::string>& keys, std::string_view line,
    const Output& out)
{
    const std::string_view alone = trimmed(line);
    const std::optional<Tag> only = alone.empty() ? std::nullopt : tag_at(alone, 0);
    std::size_t done = 0;

    // A line that holds only a block tag is not written
    if (only && only->mode != ' ' && only->end == alone.size()) {
        add_tag(open, keys, *only, out);
        return;
    }
    for (std::size_t at = line.find("{{"); at != std::string_view::npos; at = line.find("{{", at)) {
        const std::optional<Tag> tag = tag_at(line, at);
        if (!tag) {
            ++at;
            continue;
        }
        if (at > done) open.back()->push_back({.mode = 't', .text = std::string(line.substr(done, at - done)), .children = {}});
        add_tag(open, keys, *tag, out);
        done = tag->end;
        at = tag->end;
    }
    if (done < line.size()) open.back()->push_back({.mode = 't', .text = std::string(line.substr(done)), .children = {}});
}

static std::vector<Piece> parse(std::string_view text, const Output& out)
{
    std::vector<Piece> root;
    std::vector<std::vector<Piece>*> open = {&root};
    std::vector<std::string> keys;

    for (std::size_t at = 0; at < text.size();) {
        const std::size_t end = text.find('\n', at);
        const std::size_t next = end == std::string_view::npos ? text.size() : end + 1;
        add_line(open, keys, text.substr(at, next - at), out);
        at = next;
    }
    if (!keys.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser,
            out.where + ": {{#" + keys.back() + "}} is never closed");
    return root;
}

// From the innermost scope out
static const xdraft::model::Value* lookup(const std::vector<const xdraft::model::Value*>& scopes, const std::string& key)
{
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        if (!(*it)->is_object()) continue;
        const xdraft::model::Value::const_iterator found = (*it)->find(key);
        if (found != (*it)->end()) return &*found;
    }
    return nullptr;
}

static bool is_set(const xdraft::model::Value* value)
{
    if (value == nullptr || value->is_null()) return false;
    if (value->is_boolean()) return value->get<bool>();
    if (value->is_string()) return !value->get_ref<const std::string&>().empty();
    return !(value->is_array() || value->is_object()) || !value->empty();
}

static std::string text_of(const xdraft::model::Value* value)
{
    if (value == nullptr || value->is_null() || value->is_array() || value->is_object()) return "";
    if (value->is_string()) return value->get<std::string>();
    return value->dump();
}

static void write(Output& out, std::string_view text)
{
    if (out.text.size() + text.size() > XDRAFT_RENDER_LIMIT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::OutOfBounds, out.where + ": the text is too big");
    out.text += text;
}

static void render_pieces(const std::vector<Piece>& pieces, std::vector<const xdraft::model::Value*>& scopes, Output& out)
{
    for (const Piece& piece: pieces) {
        if (++out.steps > STEP_LIMIT)
            throw utils::exception::ErrorException(utils::exception::InternalCode::OutOfBounds, out.where + ": too many repetitions");
        if (piece.mode == 't') {
            write(out, piece.text);
            continue;
        }

        const xdraft::model::Value* value = lookup(scopes, piece.text);
        if (piece.mode == ' ') write(out, text_of(value));
        else if (piece.mode == '^' && !is_set(value)) render_pieces(piece.children, scopes, out);
        else if (piece.mode == '#' && is_set(value)) {
            if (!value->is_array()) {
                if (value->is_object()) scopes.push_back(value);
                render_pieces(piece.children, scopes, out);
                if (value->is_object()) scopes.pop_back();
                continue;
            }
            for (const xdraft::model::Value& item: *value) {
                scopes.push_back(&item);
                render_pieces(piece.children, scopes, out);
                scopes.pop_back();
            }
        }
    }
}

std::string xdraft::generate::render(std::string_view text, const xdraft::model::Value& context, std::string_view where)
{
    Output out{.text = "", .where = std::string(where)};
    std::vector<const xdraft::model::Value*> scopes = {&context};

    render_pieces(parse(text, out), scopes, out);
    return out.text;
}
