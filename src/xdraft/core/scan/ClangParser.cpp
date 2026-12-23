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
##  @file ClangParser.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/scan/ClangParser.hpp"
#include "xdraft/core/scan/extract.hpp"
#include <x/app/paths/files.hpp>
#include <clang-c/Index.h>
#include <algorithm>
#include <optional>
#include <array>
#include <set>

static constexpr std::array<std::string_view, 8> CLANG_EXTENSIONS = {".c", ".h", ".cpp", ".hpp", ".cc", ".hh", ".cxx", ".hxx"};

// The words of a command line, quotes and backslashes resolved
static std::vector<std::string> words_of(std::string_view command)
{
    std::vector<std::string> words;
    std::string word;
    char quote = 0;
    bool started = false;

    for (std::size_t i = 0; i < command.size(); ++i) {
        const char letter = command[i];

        if (letter == '\\' && quote != '\'' && i + 1 < command.size()) {
            word += command[++i];
            started = true;
        } else if (quote != 0) {
            if (letter == quote) quote = 0;
            else word += letter;
        } else if (letter == '"' || letter == '\'') {
            quote = letter;
            started = true;
        } else if (letter == ' ' || letter == '\t' || letter == '\n') {
            if (started) words.push_back(std::move(word));
            word.clear();
            started = false;
        } else {
            word += letter;
            started = true;
        }
    }
    if (started) words.push_back(std::move(word));
    return words;
}

// The flags of one command: include folders, defines and the standard; relative folders are made absolute
static std::vector<std::string> kept_flags(const std::vector<std::string>& words, const std::filesystem::path& folder)
{
    static constexpr std::array<std::string_view, 4> PATHS = {"-isystem", "-iquote", "-include", "-I"};
    std::vector<std::string> flags;

    for (std::size_t i = 0; i < words.size(); ++i) {
        const std::string& word = words[i];
        const auto path = std::ranges::find_if(PATHS, [&word](std::string_view flag) {return word.starts_with(flag);});

        if (path != PATHS.end()) {
            std::string value = word.substr(path->size());
            if (value.empty() && i + 1 < words.size()) value = words[++i];
            if (value.empty()) continue;
            flags.emplace_back(*path);
            flags.push_back((folder / value).lexically_normal().string());
        } else if ((word == "-D" || word == "-U") && i + 1 < words.size()) {
            flags.push_back(word + words[++i]);
        } else if (word.starts_with("-D") || word.starts_with("-U") || word.starts_with("-std=")) {
            flags.push_back(word);
        }
    }
    return flags;
}

xdraft::scan::CompileFlags xdraft::scan::compile_flags(std::string_view database)
{
    const xdraft::model::Value entries = xdraft::model::Value::parse(database, nullptr, false);
    xdraft::scan::CompileFlags flags;
    std::set<std::string> seen; // flags already shared, a pair as one

    if (!entries.is_array()) return flags;
    for (const xdraft::model::Value& entry: entries) {
        if (!entry.is_object() || !entry.contains("file") || !entry.at("file").is_string()
            || !entry.contains("directory") || !entry.at("directory").is_string())
            continue;

        const std::filesystem::path folder = entry.at("directory").get<std::string>();
        std::vector<std::string> words;
        if (entry.contains("arguments") && entry.at("arguments").is_array()) {
            for (const xdraft::model::Value& word: entry.at("arguments"))
                if (word.is_string()) words.push_back(word.get<std::string>());
        } else if (entry.contains("command") && entry.at("command").is_string()) {
            words = words_of(entry.at("command").get<std::string>());
        }

        const std::vector<std::string> kept = kept_flags(words, folder);
        flags.files[(folder / entry.at("file").get<std::string>()).lexically_normal().string()] = kept;
        for (std::size_t i = 0; i < kept.size(); ++i) {
            const bool pair = !kept[i].starts_with("-D") && !kept[i].starts_with("-U") && !kept[i].starts_with("-std=");
            const std::string key = pair ? kept[i] + " " + kept.at(i + 1) : kept[i];
            if (!kept[i].starts_with("-std=") && seen.insert(key).second) {
                flags.shared.push_back(kept[i]);
                if (pair) flags.shared.push_back(kept.at(i + 1));
            }
            if (pair) ++i;
        }
    }
    return flags;
}

static std::string taken(CXString text)
{
    const char* content = clang_getCString(text);
    std::string copy = content == nullptr ? "" : content;

    clang_disposeString(text);
    return copy;
}

static std::string spelling_of(CXCursor cursor)
{
    std::string name = taken(clang_getCursorSpelling(cursor));

    return name.starts_with('(') ? "" : name; // "(unnamed struct at ...)"
}

static std::string type_of_cursor(CXType type)
{
    return taken(clang_getTypeSpelling(type));
}

static std::string visibility_of(CXCursor cursor)
{
    const CX_CXXAccessSpecifier access = clang_getCXXAccessSpecifier(cursor);

    if (access == CX_CXXProtected) return "protected";
    return access == CX_CXXPrivate ? "private" : "public";
}

static std::vector<CXCursor> children_of(CXCursor cursor)
{
    std::vector<CXCursor> children;

    clang_visitChildren(cursor, [](CXCursor child, CXCursor, CXClientData data) {
        static_cast<std::vector<CXCursor>*>(data)->push_back(child);
        return CXChildVisit_Continue;
    }, &children);
    return children;
}

// What is used under a cursor: the types as `how`, the functions called as "calls"
struct Uses {
    std::vector<xdraft::scan::Reference>& references;
    std::string_view how;
};

static CXChildVisitResult add_use(CXCursor cursor, CXCursor, CXClientData data)
{
    Uses& uses = *static_cast<Uses*>(data);
    const CXCursorKind kind = clang_getCursorKind(cursor);

    if (kind == CXCursor_TypeRef || kind == CXCursor_TemplateRef)
        xdraft::scan::refer(uses.references, spelling_of(clang_getCursorReferenced(cursor)), uses.how);
    else if (kind == CXCursor_CallExpr)
        xdraft::scan::refer(uses.references, spelling_of(cursor), "calls");
    return CXChildVisit_Recurse;
}

static void uses_of(CXCursor cursor, std::string_view how, std::vector<xdraft::scan::Reference>& references)
{
    Uses uses{references, how};

    clang_visitChildren(cursor, add_use, &uses);
}

static std::vector<xdraft::model::Param> params_of(CXCursor function)
{
    std::vector<xdraft::model::Param> params;
    std::vector<CXCursor> arguments;
    const int count = clang_Cursor_getNumArguments(function);

    for (int i = 0; i < count; ++i)
        arguments.push_back(clang_Cursor_getArgument(function, static_cast<unsigned int>(i)));
    if (count < 0) // a template has no argument list of its own
        for (const CXCursor& child: children_of(function))
            if (clang_getCursorKind(child) == CXCursor_ParmDecl) arguments.push_back(child);
    for (const CXCursor& argument: arguments)
        params.push_back({spelling_of(argument), type_of_cursor(clang_getCursorType(argument))});
    return params;
}

static bool is_record(CXCursorKind kind)
{
    return kind == CXCursor_ClassDecl || kind == CXCursor_StructDecl || kind == CXCursor_ClassTemplate
        || kind == CXCursor_EnumDecl;
}

// A template is a class when it was written with `class`, so is a specialization
static bool is_class(CXCursor cursor)
{
    const CXCursorKind kind = clang_getCursorKind(cursor);

    if (kind == CXCursor_ClassTemplate) return clang_getTemplateCursorKind(cursor) == CXCursor_ClassDecl;
    return kind == CXCursor_ClassDecl;
}

static std::uint32_t line_of(CXCursor cursor)
{
    unsigned int line = 0;

    clang_getSpellingLocation(clang_getCursorLocation(cursor), nullptr, &line, nullptr, nullptr);
    return line;
}

struct Reading {
    xdraft::scan::ParsedFile& file;
    std::set<std::string> types; // full names already read
    bool isExact = true;
};

static void read_scope(CXCursor cursor, const std::string& scope, const int depth, Reading& reading);
static void read_type(CXCursor cursor, const std::string& name, const std::string& scope, const int depth, Reading& reading);

static void read_method(CXCursor cursor, xdraft::scan::Declaration& type)
{
    const std::string name = spelling_of(cursor);

    uses_of(cursor, "uses", type.references);
    if (name.empty() || name.starts_with('~') || name.starts_with("operator") || name == type.name) return;

    xdraft::model::Member member{.name = name, .kind = "method"};
    member.type = type_of_cursor(clang_getCursorResultType(cursor));
    member.visibility = visibility_of(cursor);
    member.params = params_of(cursor);
    member.isStatic = clang_CXXMethod_isStatic(cursor) != 0;
    member.isAbstract = clang_CXXMethod_isPureVirtual(cursor) != 0;
    type.members.push_back(std::move(member));
}

static void read_field(CXCursor cursor, xdraft::scan::Declaration& type)
{
    xdraft::model::Member member{.name = spelling_of(cursor)};

    if (member.name.empty()) return;
    member.type = type_of_cursor(clang_getCursorType(cursor));
    member.visibility = visibility_of(cursor);
    member.isStatic = clang_getCursorKind(cursor) == CXCursor_VarDecl;

    const bool shared = member.type.find_first_of("*&") != std::string::npos
        || member.type.find("shared_ptr") != std::string::npos || member.type.find("weak_ptr") != std::string::npos;
    uses_of(cursor, shared ? "aggregates" : "composes", type.references);
    type.members.push_back(std::move(member));
}

static void read_type(CXCursor cursor, const std::string& name, const std::string& scope, const int depth, Reading& reading)
{
    const std::string full = scope.empty() ? name : scope + "::" + name;

    if (name.empty() || depth >= XDRAFT_SYNTAX_DEPTH || clang_isCursorDefinition(cursor) == 0
        || !reading.types.insert(full).second)
        return;

    xdraft::scan::Declaration type{.name = name, .scope = scope, .line = line_of(cursor), .isExact = reading.isExact};

    if (clang_getCursorKind(cursor) == CXCursor_EnumDecl) {
        type.kind = "enum";
        for (const CXCursor& value: children_of(cursor))
            if (clang_getCursorKind(value) == CXCursor_EnumConstantDecl)
                type.members.push_back({.name = spelling_of(value), .kind = "value"});
        reading.file.declarations.push_back(std::move(type));
        return;
    }

    type.kind = is_class(cursor) ? "class" : "struct";
    for (const CXCursor& child: children_of(cursor)) {
        const CXCursorKind kind = clang_getCursorKind(child);

        if (kind == CXCursor_CXXBaseSpecifier) uses_of(child, "inherits", type.references);
        else if (kind == CXCursor_FieldDecl || kind == CXCursor_VarDecl) read_field(child, type);
        else if (kind == CXCursor_CXXMethod || kind == CXCursor_FunctionTemplate) read_method(child, type);
        else if (kind == CXCursor_Constructor || kind == CXCursor_Destructor) uses_of(child, "uses", type.references);
        else if (is_record(kind)) read_type(child, spelling_of(child), full, depth + 1, reading);
    }

    bool hasField = false;
    bool hasMethod = false;
    bool allAbstract = true;
    for (const xdraft::model::Member& member: type.members) {
        hasField |= member.kind == "field" && !member.isStatic;
        hasMethod |= member.kind == "method";
        allAbstract &= member.kind != "method" || member.isAbstract || member.isStatic;
    }
    if (!hasField && hasMethod && allAbstract) type.kind = "interface";
    reading.file.declarations.push_back(std::move(type));
}

// A function of a namespace, or the definition of a method outside of its class
static void read_function(CXCursor cursor, const std::string& scope, Reading& reading)
{
    const std::string name = spelling_of(cursor);
    const CXCursor owner = clang_getCursorSemanticParent(cursor);
    std::vector<xdraft::scan::Reference> references;

    if (name.empty()) return;
    uses_of(cursor, "uses", references);
    if (is_record(clang_getCursorKind(owner))) {
        const std::string ownerName = spelling_of(owner);
        const CXCursorKind kind = clang_getCursorKind(cursor);
        xdraft::scan::Addition addition{.owner = ownerName, .references = std::move(references)};
        if (kind != CXCursor_Constructor && kind != CXCursor_Destructor && !name.starts_with("operator")) {
            xdraft::model::Member member{.name = name, .kind = "method"};
            member.type = type_of_cursor(clang_getCursorResultType(cursor));
            member.visibility = visibility_of(cursor);
            member.params = params_of(cursor);
            addition.members.push_back(std::move(member));
        }
        reading.file.additions.push_back(std::move(addition));
        return;
    }
    if (name == "main" || name.starts_with("operator")) return;

    xdraft::scan::Declaration function{.name = name, .scope = scope, .kind = "function", .line = line_of(cursor)};
    function.returns = type_of_cursor(clang_getCursorResultType(cursor));
    function.isExact = reading.isExact;
    function.references = std::move(references);
    function.isLocal = clang_Cursor_getStorageClass(cursor) == CX_SC_Static || scope.ends_with("(anonymous)");
    for (const xdraft::model::Param& param: params_of(cursor))
        function.members.push_back({.name = param.name.empty() ? param.type : param.name, .kind = "param", .type = param.type});
    reading.file.declarations.push_back(std::move(function));
}

// `typedef struct {...} Name;` names a type that has no name of its own
static void read_typedef(CXCursor cursor, const std::string& scope, const int depth, Reading& reading)
{
    const CXCursor type = clang_getTypeDeclaration(clang_getTypedefDeclUnderlyingType(cursor));
    const std::string own = spelling_of(type);
    const std::string name = spelling_of(cursor);

    if (is_record(clang_getCursorKind(type)) && (own.empty() || own == name)) read_type(type, name, scope, depth, reading);
}

static void read_scope(CXCursor cursor, const std::string& scope, const int depth, Reading& reading)
{
    if (depth >= XDRAFT_SYNTAX_DEPTH) return;
    for (const CXCursor& child: children_of(cursor)) {
        const CXCursorKind kind = clang_getCursorKind(child);

        if (clang_Location_isFromMainFile(clang_getCursorLocation(child)) == 0) continue;
        if (kind == CXCursor_Namespace) {
            const std::string name = spelling_of(child);
            const std::string inner = scope + (scope.empty() ? "" : "::") + (name.empty() ? "(anonymous)" : name);
            read_scope(child, inner, depth + 1, reading);
        } else if (kind == CXCursor_LinkageSpec) {
            read_scope(child, scope, depth + 1, reading);
        } else if (is_record(kind)) {
            read_type(child, spelling_of(child), scope, depth, reading);
        } else if (kind == CXCursor_TypedefDecl) {
            read_typedef(child, scope, depth, reading);
        } else if (kind == CXCursor_FunctionDecl || kind == CXCursor_FunctionTemplate || kind == CXCursor_CXXMethod
            || kind == CXCursor_Constructor || kind == CXCursor_Destructor) {
            read_function(child, scope, reading);
        }
    }
}

static bool has_errors(CXTranslationUnit unit)
{
    const unsigned int count = clang_getNumDiagnostics(unit);
    bool found = false;

    for (unsigned int i = 0; i < count && !found; ++i) {
        const CXDiagnostic diagnostic = clang_getDiagnostic(unit, i);
        found = clang_getDiagnosticSeverity(diagnostic) >= CXDiagnostic_Error;
        clang_disposeDiagnostic(diagnostic);
    }
    return found;
}

void xdraft::scan::IndexDeleter::operator()(void* index) const // xstyle: ignore CPP-SINGLE-STATEMENT (clang-c stays out of the header)
{
    clang_disposeIndex(index);
}

std::unique_ptr<xdraft::scan::ClangParser> xdraft::scan::ClangParser::open(const std::filesystem::path& root)
{
    for (const std::filesystem::path& file: {root / "compile_commands.json", root / "build" / "compile_commands.json"}) {
        const std::optional<std::string> content = x::app::read_file(file);
        if (content.has_value())
            return std::make_unique<xdraft::scan::ClangParser>(root, xdraft::scan::compile_flags(*content));
    }
    return nullptr;
}

bool xdraft::scan::ClangParser::handles(std::string_view extension) const // xstyle: ignore CPP-SINGLE-STATEMENT (the list is of this file)
{
    return std::ranges::find(CLANG_EXTENSIONS, extension) != CLANG_EXTENSIONS.end();
}

xdraft::scan::ParsedFile xdraft::scan::ClangParser::parse(std::string_view path, std::string_view source)
{
    xdraft::scan::ParsedFile file = this->_fallback.parse(path, source);
    const std::string absolute = (this->_root / path).lexically_normal().string();
    const bool header = std::filesystem::path(path).extension().string().starts_with(".h");
    const auto known = this->_flags.files.find(absolute);
    std::vector<std::string> flags = known != this->_flags.files.end() ? known->second : this->_flags.shared;

    // A header has no command of its own, a .h may be C++
    if (header) flags.insert(flags.end(), {"-x", "c++-header"});
    if (std::ranges::none_of(flags, [](const std::string& flag) {return flag.starts_with("-std=");}))
        flags.emplace_back(file.language == "c" ? "-std=c17" : "-std=c++20");

    std::vector<const char*> arguments;
    for (const std::string& flag: flags)
        arguments.push_back(flag.c_str());

    CXUnsavedFile content{absolute.c_str(), source.data(), static_cast<unsigned long>(source.size())};
    CXTranslationUnit unit = nullptr;
    const CXErrorCode code = clang_parseTranslationUnit2(this->_index.get(), absolute.c_str(), arguments.data(),
        static_cast<int>(arguments.size()), &content, 1, CXTranslationUnit_KeepGoing, &unit);
    if (code != CXError_Success || unit == nullptr) {
        file.isComplete = false;
        return file;
    }

    const std::unique_ptr<CXTranslationUnitImpl, void (*)(CXTranslationUnit)> owned(unit, clang_disposeTranslationUnit);
    file.declarations.clear();
    file.additions.clear();
    file.isComplete = !has_errors(unit);
    Reading reading{.file = file, .isExact = file.isComplete};
    read_scope(clang_getTranslationUnitCursor(unit), "", 0, reading);
    return file;
}

xdraft::scan::ClangParser::ClangParser(const std::filesystem::path& root, xdraft::scan::CompileFlags flags)
: _root{root}, _flags{std::move(flags)}, _index{clang_createIndex(0, 0)}
{
    if (this->_index == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "libclang did not start");
}
