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
##  @file c_family.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/scan/extract.hpp"
#include <utility>

// What a declarator wraps around a name
struct Declarator {
    xdraft::scan::Node name;
    xdraft::scan::Node function; // empty: not a function
    std::string marks; // '*', '&', '[]' of the type
};

static Declarator unwrapped(xdraft::scan::Node node)
{
    Declarator declarator;

    for (int depth = 0; depth < XDRAFT_SYNTAX_DEPTH && !node.empty(); ++depth) {
        if (node.is("function_declarator")) {
            declarator.function = node;
        } else if (node.is("pointer_declarator")) {
            declarator.marks += '*';
        } else if (node.is("reference_declarator")) {
            declarator.marks += '&';
        } else if (node.is("array_declarator")) {
            declarator.marks += "[]";
        } else if (!node.is("parenthesized_declarator") && !node.is("init_declarator")) {
            declarator.name = node;
            break;
        }

        const xdraft::scan::Node inner = node.field("declarator");
        const std::vector<xdraft::scan::Node> children = node.children();
        node = !inner.empty() ? inner : (children.empty() ? xdraft::scan::Node() : children.back());
    }
    return declarator;
}

static std::string type_text(const xdraft::scan::Node& declaration, const std::string& marks)
{
    std::string text = xdraft::scan::squeezed(declaration.field("type").text());

    if (declaration.has("type_qualifier") && declaration.first("type_qualifier").text() == "const") text = "const " + text;
    return text + marks;
}

static std::vector<xdraft::model::Param> params_of(const xdraft::scan::Node& function)
{
    std::vector<xdraft::model::Param> params;

    for (const xdraft::scan::Node& node: function.field("parameters").children()) {
        if (!node.is("parameter_declaration") && !node.is("optional_parameter_declaration")) continue;

        const Declarator declarator = unwrapped(node.field("declarator"));
        const std::string type = type_text(node, declarator.marks);
        if (type == "void" && declarator.name.empty()) continue;
        params.push_back({std::string(declarator.name.text()), type});
    }
    return params;
}

static bool is_static(const xdraft::scan::Node& declaration)
{
    for (const xdraft::scan::Node& child: declaration.children())
        if (child.is("storage_class_specifier") && child.text() == "static") return true;
    return false;
}

// Constructors, destructors and operators are no part of a design
static bool is_special(std::string_view name, std::string_view owner)
{
    return name.empty() || name == owner || name.starts_with('~') || name.starts_with("operator");
}

static void method_of(const xdraft::scan::Node& node, const Declarator& declarator, const std::string& visibility,
    xdraft::scan::Declaration& type)
{
    const std::string_view name = declarator.name.text();

    if (is_special(name, type.name)) return;

    xdraft::model::Member member{.name = std::string(name), .kind = "method"};
    member.type = type_text(node, declarator.marks);
    member.visibility = visibility;
    member.params = params_of(declarator.function);
    member.isStatic = is_static(node);
    member.isAbstract = node.field("default_value").text() == "0" || node.first("pure_virtual_clause").is("pure_virtual_clause");
    type.members.push_back(std::move(member));
    xdraft::scan::refer_types(type.references, node.field("type"), "uses");
    xdraft::scan::refer_types(type.references, declarator.function.field("parameters"), "uses");
}

static void field_of(const xdraft::scan::Node& node, const std::string& visibility, xdraft::scan::Declaration& type)
{
    for (const xdraft::scan::Node& entry: node.fields("declarator")) {
        const Declarator declarator = unwrapped(entry);

        if (!declarator.function.empty() && declarator.marks.find('*') == std::string::npos) {
            method_of(node, declarator, visibility, type);
            continue;
        }
        if (declarator.name.empty()) continue;

        xdraft::model::Member member{.name = std::string(declarator.name.text())};
        member.type = type_text(node, declarator.marks);
        member.visibility = visibility;
        member.isStatic = is_static(node);

        const bool shared = member.type.find_first_of("*&") != std::string::npos
            || member.type.find("shared_ptr") != std::string::npos || member.type.find("weak_ptr") != std::string::npos;
        xdraft::scan::refer_types(type.references, node.field("type"), shared ? "aggregates" : "composes");
        type.members.push_back(std::move(member));
    }
}

static void walk(const xdraft::scan::Node& node, const std::string& scope, const int depth, xdraft::scan::ParsedFile& file);
static void type_of(const xdraft::scan::Node& node, std::string name, const std::string& scope, const int depth,
    xdraft::scan::ParsedFile& file);

static void body_of(const xdraft::scan::Node& body, xdraft::scan::Declaration& type, std::string& visibility,
    const std::string& scope, const int depth, xdraft::scan::ParsedFile& file)
{
    if (depth >= XDRAFT_SYNTAX_DEPTH) return;
    for (const xdraft::scan::Node& child: body.children()) {
        if (child.is("access_specifier")) {
            const std::string_view text = child.text();
            visibility = text.starts_with("public") ? "public" : (text.starts_with("protected") ? "protected" : "private");
        } else if (child.is("field_declaration") || child.is("declaration") || child.is("function_definition")) {
            const xdraft::scan::Node inner = child.field("type");
            if ((inner.is("class_specifier") || inner.is("struct_specifier") || inner.is("enum_specifier"))
                && !inner.field("body").empty())
                type_of(inner, "", scope + (scope.empty() ? "" : "::") + type.name, depth + 1, file);
            if (child.is("field_declaration")) {
                field_of(child, visibility, type);
            } else {
                const Declarator declarator = unwrapped(child.field("declarator"));
                if (!declarator.function.empty()) method_of(child, declarator, visibility, type);
                xdraft::scan::refer_calls(type.references, child.field("body"), "call_expression");
            }
        } else if (child.is("template_declaration") || child.type().starts_with("preproc_")) {
            body_of(child, type, visibility, scope, depth + 1, file);
        }
    }
}

// A class, a struct or an enum that has a body; `name` when the type itself has none (typedef)
static void type_of(const xdraft::scan::Node& node, std::string name, const std::string& scope, const int depth,
    xdraft::scan::ParsedFile& file)
{
    const xdraft::scan::Node body = node.field("body");

    if (!node.field("name").empty()) name = std::string(node.field("name").text());
    if (body.empty() || name.empty() || depth >= XDRAFT_SYNTAX_DEPTH) return;
    if (const std::size_t angle = name.find('<'); angle != std::string::npos) name.erase(angle); // a specialization

    xdraft::scan::Declaration type{.name = name, .scope = scope, .line = node.line(), .isExact = !node.hasError()};

    if (node.is("enum_specifier")) {
        type.kind = "enum";
        for (const xdraft::scan::Node& value: body.all("enumerator"))
            type.members.push_back({.name = std::string(value.field("name").text()), .kind = "value"});
        file.declarations.push_back(std::move(type));
        return;
    }

    std::string visibility = node.is("class_specifier") ? "private" : "public";
    type.kind = node.is("class_specifier") ? "class" : "struct";
    xdraft::scan::refer_types(type.references, node.first("base_class_clause"), "inherits");
    body_of(body, type, visibility, scope, depth, file);

    bool hasField = false;
    bool hasMethod = false;
    bool allAbstract = true;
    for (const xdraft::model::Member& member: type.members) {
        hasField |= member.kind == "field" && !member.isStatic;
        hasMethod |= member.kind == "method";
        allAbstract &= member.kind != "method" || member.isAbstract || member.isStatic;
    }
    if (!hasField && hasMethod && allAbstract) type.kind = "interface";
    file.declarations.push_back(std::move(type));
}

// A function of a namespace, or the definition of a method outside of its class
static void function_of(const xdraft::scan::Node& node, const std::string& scope, xdraft::scan::ParsedFile& file)
{
    const Declarator declarator = unwrapped(node.field("declarator"));

    if (declarator.function.empty() || declarator.name.empty()) return;

    std::string name = xdraft::scan::squeezed(declarator.name.text());
    std::vector<xdraft::scan::Reference> references;
    xdraft::scan::refer_types(references, node.field("type"), "uses");
    xdraft::scan::refer_types(references, declarator.function.field("parameters"), "uses");
    xdraft::scan::refer_calls(references, node.field("body"), "call_expression");

    const std::size_t separator = name.rfind("::");
    if (separator != std::string::npos) {
        std::string owner = name.substr(0, separator);
        name.erase(0, separator + 2);
        if (const std::size_t angle = owner.find('<'); angle != std::string::npos) owner.erase(angle);
        if (const std::size_t last = owner.rfind("::"); last != std::string::npos) owner.erase(0, last + 2);
        if (is_special(name, owner)) {
            file.additions.push_back({.owner = owner, .references = std::move(references)});
            return;
        }

        xdraft::model::Member member{.name = name, .kind = "method"};
        member.type = type_text(node, declarator.marks);
        member.params = params_of(declarator.function);
        file.additions.push_back({.owner = owner, .members = {std::move(member)}, .references = std::move(references)});
        return;
    }
    if (is_special(name, "") || name == "main") return;

    xdraft::scan::Declaration function{.name = name, .scope = scope, .kind = "function", .line = node.line()};
    function.returns = type_text(node, declarator.marks);
    function.isExact = !node.hasError();
    function.references = std::move(references);
    function.isLocal = is_static(node) || scope.ends_with("(anonymous)");
    for (const xdraft::model::Param& param: params_of(declarator.function))
        function.members.push_back({.name = param.name.empty() ? param.type : param.name, .kind = "param", .type = param.type});
    file.declarations.push_back(std::move(function));
}

static void walk(const xdraft::scan::Node& node, const std::string& scope, const int depth, xdraft::scan::ParsedFile& file)
{
    if (depth >= XDRAFT_SYNTAX_DEPTH) return;
    for (const xdraft::scan::Node& child: node.children()) {
        if (child.is("preproc_include")) {
            file.includes.push_back(std::string(child.field("path").text()));
        } else if (child.is("namespace_definition")) {
            const std::string_view name = child.field("name").text();
            const std::string inner = scope + (scope.empty() ? "" : "::") + std::string(name.empty() ? "(anonymous)" : name);
            walk(child.field("body"), inner, depth + 1, file);
        } else if (child.is("class_specifier") || child.is("struct_specifier") || child.is("enum_specifier")) {
            type_of(child, "", scope, depth, file);
        } else if (child.is("type_definition")) {
            type_of(child.field("type"), std::string(unwrapped(child.field("declarator")).name.text()), scope, depth, file);
        } else if (child.is("function_definition") || child.is("declaration")) {
            const xdraft::scan::Node type = child.field("type");
            if (type.is("class_specifier") || type.is("struct_specifier") || type.is("enum_specifier"))
                type_of(type, "", scope, depth, file);
            function_of(child, scope, file);
        } else if (child.is("template_declaration") || child.is("linkage_specification") || child.is("declaration_list")
            || child.is("ERROR") || child.type().starts_with("preproc_")) {
            walk(child, scope, depth + 1, file);
        }
    }
}

void xdraft::scan::extract_c_family(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file) // xstyle: ignore CPP-SINGLE-STATEMENT (the walk is of this file)
{
    walk(root, "", 0, file);
}
