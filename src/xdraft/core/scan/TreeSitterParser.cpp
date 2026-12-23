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
##  @file TreeSitterParser.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/scan/TreeSitterParser.hpp"
#include "xdraft/core/scan/extract.hpp"
#include <tree_sitter/api.h>
#include <algorithm>
#include <cctype>
#include <array>

extern "C" {
    const TSLanguage* tree_sitter_c(void);
    const TSLanguage* tree_sitter_cpp(void);
    const TSLanguage* tree_sitter_python(void);
    const TSLanguage* tree_sitter_rust(void);
    const TSLanguage* tree_sitter_javascript(void);
    const TSLanguage* tree_sitter_typescript(void);
    const TSLanguage* tree_sitter_tsx(void);
}

namespace {
    struct Grammar {
        std::string_view extension;
        std::string_view language;
        const TSLanguage* (*load)(void);
        void (*extract)(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file);
    };
}

// A header of C is read as C++, which holds it
static const std::array<Grammar, 17> GRAMMARS = {{
    {".c", "c", tree_sitter_c, xdraft::scan::extract_c_family},
    {".h", "cpp", tree_sitter_cpp, xdraft::scan::extract_c_family},
    {".cpp", "cpp", tree_sitter_cpp, xdraft::scan::extract_c_family},
    {".hpp", "cpp", tree_sitter_cpp, xdraft::scan::extract_c_family},
    {".cc", "cpp", tree_sitter_cpp, xdraft::scan::extract_c_family},
    {".hh", "cpp", tree_sitter_cpp, xdraft::scan::extract_c_family},
    {".cxx", "cpp", tree_sitter_cpp, xdraft::scan::extract_c_family},
    {".hxx", "cpp", tree_sitter_cpp, xdraft::scan::extract_c_family},
    {".py", "python", tree_sitter_python, xdraft::scan::extract_python},
    {".pyi", "python", tree_sitter_python, xdraft::scan::extract_python},
    {".rs", "rust", tree_sitter_rust, xdraft::scan::extract_rust},
    {".js", "javascript", tree_sitter_javascript, xdraft::scan::extract_script},
    {".jsx", "javascript", tree_sitter_javascript, xdraft::scan::extract_script},
    {".mjs", "javascript", tree_sitter_javascript, xdraft::scan::extract_script},
    {".cjs", "javascript", tree_sitter_javascript, xdraft::scan::extract_script},
    {".ts", "typescript", tree_sitter_typescript, xdraft::scan::extract_script},
    {".tsx", "typescript", tree_sitter_tsx, xdraft::scan::extract_script},
}};

static const Grammar* grammar_of(std::string_view extension)
{
    const auto it = std::ranges::find(GRAMMARS, extension, &Grammar::extension);

    return it == GRAMMARS.end() ? nullptr : &*it;
}

std::string_view xdraft::scan::language_of(std::string_view extension)
{
    const Grammar* grammar = grammar_of(extension);

    return grammar == nullptr ? std::string_view() : grammar->language;
}

void xdraft::scan::refer(std::vector<xdraft::scan::Reference>& references, std::string_view name, std::string_view how)
{
    if (name.empty()) return;
    for (const xdraft::scan::Reference& reference: references)
        if (reference.name == name && reference.how == how) return;
    references.push_back({std::string(name), std::string(how)});
}

void xdraft::scan::refer_types(std::vector<xdraft::scan::Reference>& references, const xdraft::scan::Node& node,
    std::string_view how)
{
    for (const xdraft::scan::Node& type: node.all("type_identifier"))
        xdraft::scan::refer(references, type.text(), how);
}

// The last name of `a.b.c()`, `a::b()`, `a->b()`: what a declaration may be called
void xdraft::scan::refer_calls(std::vector<xdraft::scan::Reference>& references, const xdraft::scan::Node& body,
    std::string_view node_type)
{
    for (const xdraft::scan::Node& call: body.all(node_type)) {
        const std::string_view function = call.field("function").text();
        std::size_t start = function.size();

        while (start > 0 && (std::isalnum(static_cast<unsigned char>(function.at(start - 1))) || function.at(start - 1) == '_'))
            --start;
        xdraft::scan::refer(references, function.substr(start), "calls");
    }
}

void xdraft::scan::ParserDeleter::operator()(TSParser* parser) const // xstyle: ignore CPP-SINGLE-STATEMENT (tree_sitter stays out of the header)
{
    ts_parser_delete(parser);
}

bool xdraft::scan::TreeSitterParser::handles(std::string_view extension) const // xstyle: ignore CPP-SINGLE-STATEMENT (the grammars are of this file)
{
    return grammar_of(extension) != nullptr;
}

xdraft::scan::ParsedFile xdraft::scan::TreeSitterParser::parse(std::string_view path, std::string_view source)
{
    const std::size_t dot = path.rfind('.');
    const Grammar* grammar = grammar_of(dot == std::string_view::npos ? std::string_view() : path.substr(dot));
    xdraft::scan::ParsedFile file{.path = std::string(path)};

    if (grammar == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no parser for " + file.path);
    file.language = grammar->language;
    if (!ts_parser_set_language(this->_parser.get(), grammar->load()))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "the grammar of " + file.language + " does not fit this tree-sitter");

    TSTree* tree = ts_parser_parse_string(this->_parser.get(), nullptr, source.data(), static_cast<std::uint32_t>(source.size()));
    if (tree == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "not parsed: " + file.path);

    const std::unique_ptr<TSTree, void (*)(TSTree*)> owned(tree, ts_tree_delete);
    const xdraft::scan::Node root(ts_tree_root_node(tree), source);
    file.isComplete = !root.hasError();
    grammar->extract(root, file);
    return file;
}

xdraft::scan::TreeSitterParser::TreeSitterParser(void)
: _parser{ts_parser_new()}
{
    /* Nothing */
}
