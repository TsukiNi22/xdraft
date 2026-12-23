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
##  @file python.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/scan/extract.hpp"
#include <algorithm>
#include <utility>
#include <map>

// Names of the annotated parameters of a function, with their type
using Annotations = std::map<std::string, std::string, std::less<>>;

static std::string visibility_of(std::string_view name)
{
    return name.starts_with('_') ? "private" : "public";
}

static bool is_dunder(std::string_view name)
{
    return name.starts_with("__") && name.ends_with("__");
}

static bool has_member(const xdraft::scan::Declaration& type, std::string_view name)
{
    return std::ranges::any_of(type.members, [name](const xdraft::model::Member& member) {return member.name == name;});
}

static void refer_annotation(std::vector<xdraft::scan::Reference>& references, const xdraft::scan::Node& type,
    std::string_view how)
{
    for (const xdraft::scan::Node& name: type.all("identifier"))
        xdraft::scan::refer(references, name.text(), how);
}

static std::vector<xdraft::model::Param> params_of(const xdraft::scan::Node& function,
    std::vector<xdraft::scan::Reference>& references)
{
    std::vector<xdraft::model::Param> params;

    for (const xdraft::scan::Node& node: function.field("parameters").children()) {
        xdraft::model::Param param;
        const xdraft::scan::Node type = node.field("type");

        if (node.is("identifier")) param.name = std::string(node.text());
        else if (!node.field("name").empty()) param.name = std::string(node.field("name").text());
        else param.name = std::string(node.first("identifier").text());
        if (param.name.empty() || param.name == "self" || param.name == "cls") continue;
        param.type = xdraft::scan::squeezed(type.text());
        refer_annotation(references, type, "uses");
        params.push_back(std::move(param));
    }
    return params;
}

// `self.x = ...` of a method: the fields of a class are often written there
static void fields_of_body(const xdraft::scan::Node& body, const Annotations& annotations, xdraft::scan::Declaration& type)
{
    for (const xdraft::scan::Node& assignment: body.all("assignment")) {
        const xdraft::scan::Node left = assignment.field("left");
        if (!left.is("attribute") || left.field("object").text() != "self") continue;

        const std::string name(left.field("attribute").text());
        if (name.empty() || has_member(type, name)) continue;

        const xdraft::scan::Node right = assignment.field("right");
        xdraft::model::Member member{.name = name};
        member.visibility = visibility_of(name);
        member.type = xdraft::scan::squeezed(assignment.field("type").text());
        refer_annotation(type.references, assignment.field("type"), "composes");
        if (right.is("call")) { // made here: owned
            const std::string_view made = right.field("function").text();
            xdraft::scan::refer(type.references, made, "composes");
            if (member.type.empty() && !made.empty() && made.front() >= 'A' && made.front() <= 'Z') member.type = std::string(made);
        } else if (const auto it = annotations.find(right.text()); it != annotations.end()) { // given: shared
            if (member.type.empty()) member.type = it->second;
            xdraft::scan::refer(type.references, it->second, "aggregates");
        }
        type.members.push_back(std::move(member));
    }
}

static void method_of(const xdraft::scan::Node& function, const std::vector<xdraft::scan::Node>& decorators,
    xdraft::scan::Declaration& type)
{
    const std::string name(function.field("name").text());
    const xdraft::scan::Node body = function.field("body");
    xdraft::model::Member member{.name = name, .kind = "method"};

    member.params = params_of(function, type.references);

    Annotations annotations;
    for (const xdraft::model::Param& param: member.params)
        if (!param.type.empty()) annotations[param.name] = param.type;
    fields_of_body(body, annotations, type);
    xdraft::scan::refer_calls(type.references, body, "call");
    if (name.empty() || is_dunder(name)) return;

    member.visibility = visibility_of(name);
    member.type = xdraft::scan::squeezed(function.field("return_type").text());
    refer_annotation(type.references, function.field("return_type"), "uses");
    for (const xdraft::scan::Node& decorator: decorators) {
        const std::string_view text = decorator.text();
        member.isStatic |= text == "@staticmethod" || text == "@classmethod";
        member.isAbstract |= text.ends_with("abstractmethod");
        if (text == "@property") { // read like a field
            if (!has_member(type, name))
                type.members.push_back({.name = name, .type = member.type, .visibility = member.visibility});
            return;
        }
    }
    if (!has_member(type, name)) type.members.push_back(std::move(member));
}

static std::vector<xdraft::scan::Node> decorators_of(const xdraft::scan::Node& node)
{
    std::vector<xdraft::scan::Node> decorators;

    for (const xdraft::scan::Node& child: node.children())
        if (child.is("decorator")) decorators.push_back(child);
    return decorators;
}

static void walk(const xdraft::scan::Node& node, const std::string& scope, const int depth, xdraft::scan::ParsedFile& file);

static void class_of(const xdraft::scan::Node& node, const std::string& scope, const int depth, xdraft::scan::ParsedFile& file)
{
    const std::string name(node.field("name").text());

    if (name.empty() || depth >= XDRAFT_SYNTAX_DEPTH) return;

    xdraft::scan::Declaration type{.name = name, .scope = scope, .kind = "class", .line = node.line()};
    bool isEnum = false;
    bool isAbstract = false;
    bool isProtocol = false;

    type.isExact = !node.hasError();
    for (const xdraft::scan::Node& base: node.field("superclasses").children()) {
        if (base.is("keyword_argument")) continue;

        std::string_view written = base.is("subscript") ? base.field("value").text() : base.text();
        if (const std::size_t dot = written.rfind('.'); dot != std::string_view::npos) written.remove_prefix(dot + 1);
        if (written.ends_with("Enum") || written.ends_with("Flag")) isEnum = true;
        else if (written == "ABC") isAbstract = true;
        else if (written == "Protocol") isProtocol = true;
        else if (written != "object") xdraft::scan::refer(type.references, written, "inherits");
    }

    for (const xdraft::scan::Node& child: node.field("body").children()) {
        const xdraft::scan::Node definition = child.is("decorated_definition") ? child.field("definition") : child;

        if (definition.is("function_definition")) {
            method_of(definition, decorators_of(child), type);
        } else if (definition.is("class_definition")) {
            class_of(definition, scope + (scope.empty() ? "" : "::") + name, depth + 1, file);
        } else if (child.is("expression_statement")) {
            const xdraft::scan::Node assignment = child.first("assignment");
            const xdraft::scan::Node left = assignment.field("left");
            const std::string field(left.text());
            if (!left.is("identifier") || is_dunder(field) || has_member(type, field)) continue;
            if (isEnum) {
                type.members.push_back({.name = field, .kind = "value"});
                continue;
            }
            type.members.push_back({.name = field, .type = xdraft::scan::squeezed(assignment.field("type").text()),
                .visibility = visibility_of(field)});
            refer_annotation(type.references, assignment.field("type"), "composes");
        }
    }

    const bool allAbstract = std::ranges::all_of(type.members,
        [](const xdraft::model::Member& member) {return member.kind == "method" && member.isAbstract;});
    if (isEnum) type.kind = "enum";
    else if ((isProtocol || (isAbstract && allAbstract)) && !type.members.empty()) type.kind = "interface";
    file.declarations.push_back(std::move(type));
}

static void function_of(const xdraft::scan::Node& node, const std::string& scope, xdraft::scan::ParsedFile& file)
{
    const std::string name(node.field("name").text());

    if (name.empty() || is_dunder(name) || name == "main") return;

    xdraft::scan::Declaration function{.name = name, .scope = scope, .kind = "function", .line = node.line()};
    function.isExact = !node.hasError();
    function.isLocal = name.starts_with('_');
    function.returns = xdraft::scan::squeezed(node.field("return_type").text());
    for (const xdraft::model::Param& param: params_of(node, function.references))
        function.members.push_back({.name = param.name, .kind = "param", .type = param.type});
    refer_annotation(function.references, node.field("return_type"), "uses");
    xdraft::scan::refer_calls(function.references, node.field("body"), "call");
    file.declarations.push_back(std::move(function));
}

// The top of a module, and what it holds under a condition
static void walk(const xdraft::scan::Node& node, const std::string& scope, const int depth, xdraft::scan::ParsedFile& file)
{
    if (depth >= XDRAFT_SYNTAX_DEPTH) return;
    for (const xdraft::scan::Node& child: node.children()) {
        const xdraft::scan::Node definition = child.is("decorated_definition") ? child.field("definition") : child;

        if (definition.is("class_definition")) {
            class_of(definition, scope, depth, file);
        } else if (definition.is("function_definition")) {
            function_of(definition, scope, file);
        } else if (child.is("import_from_statement")) {
            file.includes.push_back(std::string(child.field("module_name").text()));
        } else if (child.is("import_statement")) {
            for (const xdraft::scan::Node& name: child.fields("name"))
                file.includes.push_back(std::string(name.is("aliased_import") ? name.field("name").text() : name.text()));
        } else if (child.is("if_statement") || child.is("try_statement") || child.is("block") || child.is("ERROR")
            || child.type().ends_with("_clause")) {
            walk(child, scope, depth + 1, file);
        }
    }
}

void xdraft::scan::extract_python(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file) // xstyle: ignore CPP-SINGLE-STATEMENT (the walk is of this file)
{
    walk(root, "", 0, file);
}
