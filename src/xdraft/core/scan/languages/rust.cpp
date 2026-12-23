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
##  @file rust.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/scan/extract.hpp"
#include <utility>

static std::string visibility_of(const xdraft::scan::Node& node)
{
    const std::string_view written = node.first("visibility_modifier").text();

    if (written.empty()) return "private";
    return written == "pub" ? "public" : "internal"; // pub(crate), pub(super)
}

// `Store<T>`, `crate::model::Store`, `&Store`: the name of the type
static std::string named(const xdraft::scan::Node& type)
{
    std::string_view text = type.is("generic_type") ? type.field("type").text() : type.text();

    if (const std::size_t separator = text.rfind("::"); separator != std::string_view::npos) text.remove_prefix(separator + 2);
    return std::string(text);
}

static xdraft::model::Member method_of(const xdraft::scan::Node& node, std::vector<xdraft::scan::Reference>& references)
{
    xdraft::model::Member member{.name = std::string(node.field("name").text()), .kind = "method"};
    const xdraft::scan::Node parameters = node.field("parameters");

    member.type = xdraft::scan::squeezed(node.field("return_type").text());
    member.visibility = visibility_of(node);
    member.isStatic = parameters.first("self_parameter").empty();
    for (const xdraft::scan::Node& parameter: parameters.children()) {
        if (!parameter.is("parameter")) continue;
        member.params.push_back({std::string(parameter.field("pattern").text()),
            xdraft::scan::squeezed(parameter.field("type").text())});
    }
    xdraft::scan::refer_types(references, parameters, "uses");
    xdraft::scan::refer_types(references, node.field("return_type"), "uses");
    xdraft::scan::refer_calls(references, node.field("body"), "call_expression");
    return member;
}

static void struct_of(const xdraft::scan::Node& node, xdraft::scan::Declaration& type)
{
    for (const xdraft::scan::Node& field: node.field("body").children()) {
        if (!field.is("field_declaration")) continue;

        xdraft::model::Member member{.name = std::string(field.field("name").text())};
        member.type = xdraft::scan::squeezed(field.field("type").text());
        member.visibility = visibility_of(field);

        const bool shared = member.type.starts_with('&') || member.type.find("Rc<") != std::string::npos
            || member.type.find("Arc<") != std::string::npos || member.type.starts_with('*');
        xdraft::scan::refer_types(type.references, field.field("type"), shared ? "aggregates" : "composes");
        type.members.push_back(std::move(member));
    }
}

static void trait_of(const xdraft::scan::Node& node, xdraft::scan::Declaration& type)
{
    xdraft::scan::refer_types(type.references, node.field("bounds"), "inherits");
    for (const xdraft::scan::Node& item: node.field("body").children()) {
        if (!item.is("function_signature_item") && !item.is("function_item")) continue;

        xdraft::model::Member member = method_of(item, type.references);
        member.visibility = "public";
        member.isAbstract = item.is("function_signature_item");
        type.members.push_back(std::move(member));
    }
}

static void impl_of(const xdraft::scan::Node& node, xdraft::scan::ParsedFile& file)
{
    xdraft::scan::Addition addition{.owner = named(node.field("type"))};
    const xdraft::scan::Node trait = node.field("trait");

    if (addition.owner.empty()) return;
    if (!trait.empty()) xdraft::scan::refer(addition.references, named(trait), "implements");
    for (const xdraft::scan::Node& item: node.field("body").children()) {
        if (!item.is("function_item")) continue;

        xdraft::model::Member member = method_of(item, addition.references);
        if (trait.empty()) addition.members.push_back(std::move(member)); // those of a trait are declared by it
        else {
            member.visibility = "public";
            addition.members.push_back(std::move(member));
        }
    }
    file.additions.push_back(std::move(addition));
}

static void walk(const xdraft::scan::Node& node, const std::string& scope, const int depth, xdraft::scan::ParsedFile& file)
{
    if (depth >= XDRAFT_SYNTAX_DEPTH) return;
    for (const xdraft::scan::Node& child: node.children()) {
        const std::string name(child.field("name").text());
        xdraft::scan::Declaration type{.name = name, .scope = scope, .line = child.line(), .isExact = !child.hasError()};

        if (child.is("struct_item") || child.is("union_item")) {
            type.kind = "struct";
            struct_of(child, type);
        } else if (child.is("enum_item")) {
            type.kind = "enum";
            for (const xdraft::scan::Node& variant: child.field("body").children())
                if (variant.is("enum_variant"))
                    type.members.push_back({.name = std::string(variant.field("name").text()), .kind = "value"});
        } else if (child.is("trait_item")) {
            type.kind = "interface";
            trait_of(child, type);
        } else if (child.is("function_item")) {
            if (name == "main") continue;
            type.kind = "function";
            const xdraft::model::Member method = method_of(child, type.references);
            type.returns = method.type;
            for (const xdraft::model::Param& param: method.params)
                type.members.push_back({.name = param.name, .kind = "param", .type = param.type});
        } else if (child.is("impl_item")) {
            impl_of(child, file);
            continue;
        } else if (child.is("mod_item")) {
            // the tests of a module are no part of its design
            if (name != "tests") walk(child.field("body"), scope + (scope.empty() ? "" : "::") + name, depth + 1, file);
            continue;
        } else if (child.is("use_declaration")) {
            file.includes.push_back(xdraft::scan::squeezed(child.field("argument").text()));
            continue;
        } else {
            continue;
        }
        if (!type.name.empty()) file.declarations.push_back(std::move(type));
    }
}

void xdraft::scan::extract_rust(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file) // xstyle: ignore CPP-SINGLE-STATEMENT (the walk is of this file)
{
    walk(root, "", 0, file);
}
