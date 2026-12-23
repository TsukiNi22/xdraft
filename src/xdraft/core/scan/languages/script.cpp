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
##  @file script.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/scan/extract.hpp"
#include <algorithm>
#include <utility>
#include <cctype>

static std::string annotation(const xdraft::scan::Node& node)
{
    std::string text = xdraft::scan::squeezed(node.text());

    if (text.starts_with(':')) text = xdraft::scan::squeezed(std::string_view(text).substr(1));
    return text;
}

static bool is_capitalized(std::string_view name)
{
    return !name.empty() && std::isupper(static_cast<unsigned char>(name.front()));
}

static bool is_hook(std::string_view name)
{
    return name.size() > 3 && name.starts_with("use") && is_capitalized(name.substr(3));
}

static bool has_member(const xdraft::scan::Declaration& type, std::string_view name)
{
    return std::ranges::any_of(type.members, [name](const xdraft::model::Member& member) {return member.name == name;});
}

static std::vector<xdraft::model::Param> params_of(const xdraft::scan::Node& function,
    std::vector<xdraft::scan::Reference>& references)
{
    std::vector<xdraft::model::Param> params;

    for (const xdraft::scan::Node& node: function.field("parameters").children()) {
        xdraft::scan::Node pattern = node;

        if (node.is("required_parameter") || node.is("optional_parameter")) pattern = node.field("pattern");
        else if (node.is("assignment_pattern")) pattern = node.field("left");
        if (!pattern.is("identifier") && !pattern.is("rest_pattern")) continue; // destructured: no name to give
        params.push_back({std::string(pattern.text()), annotation(node.field("type"))});
        xdraft::scan::refer_types(references, node.field("type"), "uses");
    }
    return params;
}

static void body_references(const xdraft::scan::Node& body, std::vector<xdraft::scan::Reference>& references)
{
    xdraft::scan::refer_calls(references, body, "call_expression");
    for (const xdraft::scan::Node& made: body.all("new_expression"))
        xdraft::scan::refer(references, made.field("constructor").text(), "composes");
    for (const xdraft::scan::Node& element: body.all("jsx_opening_element"))
        if (is_capitalized(element.field("name").text()))
            xdraft::scan::refer(references, element.field("name").text(), "renders");
    for (const xdraft::scan::Node& element: body.all("jsx_self_closing_element"))
        if (is_capitalized(element.field("name").text()))
            xdraft::scan::refer(references, element.field("name").text(), "renders");
}

// `this.x = ...` of a constructor: the fields of a javascript class are written there
static void fields_of_constructor(const xdraft::scan::Node& constructor, xdraft::scan::Declaration& type)
{
    for (const xdraft::scan::Node& parameter: constructor.field("parameters").children()) {
        if (parameter.first("accessibility_modifier").empty()) continue; // typescript: a parameter that is a field

        const std::string name(parameter.field("pattern").text());
        if (name.empty() || has_member(type, name)) continue;
        type.members.push_back({.name = name, .type = annotation(parameter.field("type")),
            .visibility = std::string(parameter.first("accessibility_modifier").text())});
        xdraft::scan::refer_types(type.references, parameter.field("type"), "aggregates");
    }
    for (const xdraft::scan::Node& assignment: constructor.field("body").all("assignment_expression")) {
        const xdraft::scan::Node left = assignment.field("left");
        if (!left.is("member_expression") || left.field("object").text() != "this") continue;

        std::string name(left.field("property").text());
        const bool isPrivate = name.starts_with('#');
        if (isPrivate) name.erase(0, 1);
        if (name.empty() || has_member(type, name)) continue;
        type.members.push_back({.name = name, .visibility = isPrivate ? "private" : "public"});
    }
}

static void member_of(const xdraft::scan::Node& node, xdraft::scan::Declaration& type)
{
    const bool isMethod = node.is("method_definition") || node.is("method_signature") || node.is("abstract_method_signature");
    const bool isField = node.is("field_definition") || node.is("public_field_definition") || node.is("property_signature");

    if (!isMethod && !isField) return;

    std::string name(node.field(node.is("field_definition") ? "property" : "name").text());
    xdraft::model::Member member{.kind = isMethod ? "method" : "field"};

    if (name.starts_with('#')) {
        name.erase(0, 1);
        member.visibility = "private";
    }
    if (!node.first("accessibility_modifier").empty())
        member.visibility = std::string(node.first("accessibility_modifier").text());
    member.name = name;
    member.isStatic = node.has("static");
    if (isMethod) {
        body_references(node.field("body"), type.references);
        if (name == "constructor") {
            fields_of_constructor(node, type);
            return;
        }
        member.params = params_of(node, type.references);
        member.type = annotation(node.field("return_type"));
        member.isAbstract = node.is("abstract_method_signature");
        xdraft::scan::refer_types(type.references, node.field("return_type"), "uses");
        if (node.has("get") || node.has("set")) { // read and written like a field
            member.kind = "field";
            member.params.clear();
        }
    } else {
        member.type = annotation(node.field("type"));
        xdraft::scan::refer_types(type.references, node.field("type"), "composes");
        body_references(node.field("value"), type.references);
    }
    if (!name.empty() && name.front() != '[' && !has_member(type, name)) type.members.push_back(std::move(member));
}

static xdraft::scan::Declaration declared(const xdraft::scan::Node& node, const std::string& name, const std::string& kind)
{
    xdraft::scan::Declaration declaration{.name = name, .kind = kind, .line = node.line()};

    declaration.isExact = !node.hasError();
    return declaration;
}

static void class_of(const xdraft::scan::Node& node, const std::string& name, xdraft::scan::ParsedFile& file)
{
    xdraft::scan::Declaration type = declared(node, name, "class");
    const xdraft::scan::Node heritage = node.first("class_heritage");
    const xdraft::scan::Node extends = heritage.first("extends_clause");

    if (name.empty()) return;
    if (!extends.empty()) {
        xdraft::scan::refer(type.references, extends.field("value").text(), "inherits");
    } else if (heritage.first("implements_clause").empty()) { // javascript: the heritage is the expression
        const std::vector<xdraft::scan::Node> base = heritage.children();
        if (!base.empty()) xdraft::scan::refer(type.references, base.front().text(), "inherits");
    }
    xdraft::scan::refer_types(type.references, heritage.first("implements_clause"), "implements");
    for (const xdraft::scan::Node& child: node.field("body").children())
        member_of(child, type);
    file.declarations.push_back(std::move(type));
}

static void interface_of(const xdraft::scan::Node& node, xdraft::scan::ParsedFile& file)
{
    xdraft::scan::Declaration type = declared(node, std::string(node.field("name").text()), "interface");

    xdraft::scan::refer_types(type.references, node.first("extends_type_clause"), "inherits");
    for (const xdraft::scan::Node& child: node.field("body").children())
        member_of(child, type);
    if (!type.name.empty()) file.declarations.push_back(std::move(type));
}

static void enum_of(const xdraft::scan::Node& node, xdraft::scan::ParsedFile& file)
{
    xdraft::scan::Declaration type = declared(node, std::string(node.field("name").text()), "enum");

    for (const xdraft::scan::Node& child: node.field("body").children()) {
        const std::string_view value = child.is("enum_assignment") ? child.field("name").text() : child.text();
        if (child.is("enum_assignment") || child.is("property_identifier"))
            type.members.push_back({.name = std::string(value), .kind = "value"});
    }
    if (!type.name.empty()) file.declarations.push_back(std::move(type));
}

// What a component shows of itself: its props, its state
static void component_of(const xdraft::scan::Node& function, xdraft::scan::Declaration& component)
{
    for (const xdraft::scan::Node& parameter: function.field("parameters").children()) {
        const xdraft::scan::Node pattern = parameter.is("required_parameter") ? parameter.field("pattern") : parameter;

        for (const xdraft::scan::Node& prop: pattern.children()) {
            std::string_view name = prop.text();
            if (prop.is("object_assignment_pattern")) name = prop.field("left").text();
            else if (prop.is("pair_pattern")) name = prop.field("key").text();
            else if (!prop.is("shorthand_property_identifier_pattern")) continue;
            component.members.push_back({.name = std::string(name), .kind = "prop"});
        }
    }
    for (const xdraft::scan::Node& declarator: function.field("body").all("variable_declarator")) {
        const xdraft::scan::Node name = declarator.field("name");
        const std::vector<xdraft::scan::Node> bound = name.children();
        if (!name.is("array_pattern") || bound.empty()) continue;
        if (declarator.field("value").field("function").text() != "useState") continue;
        component.members.push_back({.name = std::string(bound.front().text()), .kind = "state"});
    }
}

static void function_of(const xdraft::scan::Node& node, const std::string& name, const bool isExported,
    xdraft::scan::ParsedFile& file)
{
    const xdraft::scan::Node body = node.field("body");
    const bool isComponent = is_capitalized(name)
        && (!body.all("jsx_element").empty() || !body.all("jsx_self_closing_element").empty()
        || body.is("jsx_element") || body.is("jsx_self_closing_element"));

    if (name.empty() || name == "main") return;

    xdraft::scan::Declaration function = declared(node, name, isComponent ? "component" : "function");
    if (is_hook(name)) function.kind = "hook";
    function.returns = annotation(node.field("return_type"));
    function.isLocal = !isExported;
    body_references(body, function.references);
    xdraft::scan::refer_types(function.references, node.field("return_type"), "uses");

    const std::vector<xdraft::model::Param> params = params_of(node, function.references);
    if (isComponent) {
        component_of(node, function);
    } else {
        for (const xdraft::model::Param& param: params)
            function.members.push_back({.name = param.name, .kind = "param", .type = param.type});
    }
    file.declarations.push_back(std::move(function));
}

static void variables_of(const xdraft::scan::Node& node, const bool isExported, xdraft::scan::ParsedFile& file)
{
    for (const xdraft::scan::Node& declarator: node.children()) {
        if (!declarator.is("variable_declarator")) continue;

        const std::string name(declarator.field("name").text());
        const xdraft::scan::Node value = declarator.field("value");

        if (value.is("arrow_function") || value.is("function_expression") || value.is("function")) {
            function_of(value, name, isExported, file);
        } else if (value.is("class")) {
            class_of(value, name, file);
        } else if (value.is("call_expression") && value.field("function").text().ends_with("createContext")) {
            file.declarations.push_back(declared(declarator, name, "context"));
        } else if (value.is("call_expression") && value.field("function").text() == "require") {
            const std::vector<xdraft::scan::Node> arguments = value.field("arguments").children();
            if (!arguments.empty()) file.includes.push_back(xdraft::scan::unquoted(arguments.front().text()));
        }
    }
}

static void walk(const xdraft::scan::Node& node, const bool isExported, const int depth, xdraft::scan::ParsedFile& file)
{
    if (depth >= XDRAFT_SYNTAX_DEPTH) return;
    for (const xdraft::scan::Node& child: node.children()) {
        if (child.is("class_declaration") || child.is("abstract_class_declaration") || child.is("class")) {
            class_of(child, std::string(child.field("name").text()), file);
        } else if (child.is("interface_declaration")) {
            interface_of(child, file);
        } else if (child.is("enum_declaration")) {
            enum_of(child, file);
        } else if (child.is("function_declaration") || child.is("generator_function_declaration")) {
            function_of(child, std::string(child.field("name").text()), isExported, file);
        } else if (child.is("lexical_declaration") || child.is("variable_declaration")) {
            variables_of(child, isExported, file);
        } else if (child.is("import_statement")) {
            file.includes.push_back(xdraft::scan::unquoted(child.field("source").text()));
        } else if (child.is("export_statement")) {
            if (!child.field("source").empty()) file.includes.push_back(xdraft::scan::unquoted(child.field("source").text()));
            walk(child, true, depth + 1, file);
        } else if (child.is("internal_module") || child.is("module") || child.is("ambient_declaration")
            || child.is("statement_block") || child.is("expression_statement") || child.is("ERROR")) {
            walk(child.field("body").empty() ? child : child.field("body"), isExported, depth + 1, file);
        }
    }
}

void xdraft::scan::extract_script(const xdraft::scan::Node& root, xdraft::scan::ParsedFile& file) // xstyle: ignore CPP-SINGLE-STATEMENT (the walk is of this file)
{
    walk(root, false, 0, file);
}
