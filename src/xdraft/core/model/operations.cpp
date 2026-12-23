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
##  @file operations.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/operations.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>

[[noreturn]] static void refuse(const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, why);
}

std::string xdraft::model::signature_of(const xdraft::model::Member& member)
{
    std::string signature = member.name + "(";

    for (const xdraft::model::Param& param: member.params)
        signature += param.type + ",";
    return signature + ")";
}

// Records the state of an element before its first change
static void touch(const xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id)
{
    if (changes.contains(id)) return;

    const auto it = elements.find(id);
    changes[id].before = it == elements.end() ? std::nullopt : std::optional<xdraft::model::Element>(it->second);
}

static xdraft::model::Element& existing(xdraft::model::Elements& elements, const std::string& id)
{
    const auto it = elements.find(id);

    if (it == elements.end()) refuse("unknown element: '" + id + "'");
    return it->second;
}

// Two names of one module must not differ only by their case (Windows, macOS)
static void check_free(const xdraft::model::Elements& elements, const std::string& id)
{
    std::string lower = id;

    std::ranges::transform(lower, lower.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
    for (const auto &[other, element]: elements) {
        std::string otherLower = other;
        std::ranges::transform(otherLower, otherLower.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
        if (otherLower == lower) refuse("'" + other + "' already exists");
    }
}

static void add_modules(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id)
{
    const std::string module = xdraft::model::module_of(id);

    if (module.empty()) return;

    const auto it = elements.find(module);
    if (it != elements.end()) {
        if (it->second.kind != xdraft::model::MODULE_KIND) refuse("'" + module + "' is not a module, nothing can be put in it");
        return;
    }
    add_modules(elements, changes, module);
    check_free(elements, module);
    touch(elements, changes, module);
    elements.emplace(module, xdraft::model::Element{.id = module, .kind = std::string(xdraft::model::MODULE_KIND)});
}

static std::vector<std::string> subtree(const xdraft::model::Elements& elements, const std::string& id)
{
    std::vector<std::string> ids;

    for (const auto &[other, element]: elements)
        if (xdraft::model::is_under(other, id)) ids.push_back(other);
    return ids;
}

static void add(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id, const xdraft::model::Value& op)
{
    xdraft::model::check_id(id);
    check_free(elements, id);
    add_modules(elements, changes, id);
    touch(elements, changes, id);

    xdraft::model::Element element = xdraft::model::element_from(id, op);
    element.source = {};
    elements.emplace(id, std::move(element));
}

static void set(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id, const xdraft::model::Value& op)
{
    xdraft::model::Element& element = existing(elements, id);

    touch(elements, changes, id);
    if (op.contains("kind")) {
        const std::string kind = xdraft::model::text_of(op, "kind", id);
        if (kind.empty()) refuse("an element needs a kind");
        if ((kind == xdraft::model::MODULE_KIND) != (element.kind == xdraft::model::MODULE_KIND))
            refuse("a module cannot become an element, nor the reverse");
        element.kind = kind;
    }
    if (op.contains("summary")) element.summary = xdraft::model::text_of(op, "summary", id);
    if (op.contains("visibility")) element.visibility = xdraft::model::text_of(op, "visibility", id, "public");
    if (op.contains("tags")) element.tags = xdraft::model::texts_of(op, "tags", id);
    if (const auto it = op.find("fields"); it != op.end()) {
        if (!it->is_object()) refuse("'fields' must be a table");
        for (const auto &[name, value]: it->items()) {
            if (value.is_null()) element.fields.erase(name);
            else element.fields[name] = value;
        }
    }
}

static void member_put(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id, const xdraft::model::Value& op)
{
    xdraft::model::Element& element = existing(elements, id);
    const auto value = op.find("member");

    if (value == op.end()) refuse("member_put needs 'member'");

    const xdraft::model::Member member = xdraft::model::member_from(*value, id);
    const std::string signature = xdraft::model::signature_of(member);
    const auto it = std::ranges::find_if(element.members, [&](const xdraft::model::Member& m) {return xdraft::model::signature_of(m) == signature;});

    touch(elements, changes, id);
    if (it == element.members.end()) element.members.push_back(member);
    else *it = member;
}

static void member_remove(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id, const xdraft::model::Value& op)
{
    xdraft::model::Element& element = existing(elements, id);
    const std::string name = xdraft::model::text_of(op, "name", id);
    const bool typed = op.contains("params");
    xdraft::model::Member wanted{.name = name};
    std::vector<std::size_t> found;

    if (typed)
        for (const xdraft::model::Value& param: op["params"])
            wanted.params.push_back({"", param.is_string() ? param.get<std::string>() : xdraft::model::text_of(param, "type", id)});
    for (std::size_t i = 0; i < element.members.size(); ++i) {
        const xdraft::model::Member& member = element.members[i];
        if (member.name != name) continue;
        if (typed && xdraft::model::signature_of(member) != xdraft::model::signature_of(wanted)) continue;
        found.push_back(i);
    }
    if (found.empty()) refuse("'" + id + "' has no member '" + name + "'");
    if (found.size() > 1) refuse("'" + name + "' has overloads in '" + id + "', give their 'params'");
    touch(elements, changes, id);
    element.members.erase(element.members.begin() + static_cast<std::ptrdiff_t>(found.front()));
}

static void link(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id, const xdraft::model::Value& op)
{
    xdraft::model::Element& element = existing(elements, id);
    const xdraft::model::Link link = xdraft::model::link_from(op, id);
    const auto it = std::ranges::find_if(element.links, [&](const xdraft::model::Link& l) {return l.kind == link.kind && l.to == link.to;});

    (void)existing(elements, link.to);
    touch(elements, changes, id);
    if (it == element.links.end()) element.links.push_back(link);
    else it->label = link.label;
}

static void unlink(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id, const xdraft::model::Value& op)
{
    xdraft::model::Element& element = existing(elements, id);
    const std::string kind = xdraft::model::text_of(op, "kind", id);
    const std::string to = xdraft::model::text_of(op, "to", id);
    const auto matches = [&](const xdraft::model::Link& l) {return l.to == to && (kind.empty() || l.kind == kind);}; // xstyle: ignore CPP-AUTO (a lambda has no type to write)

    if (std::ranges::none_of(element.links, matches)) refuse("'" + id + "' has no such link to '" + to + "'");
    touch(elements, changes, id);
    std::erase_if(element.links, matches);
}

static void rename(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id, const xdraft::model::Value& op)
{
    const std::string to = xdraft::model::text_of(op, "to", id);

    (void)existing(elements, id);
    xdraft::model::check_id(to);
    if (to == id) return;
    if (xdraft::model::is_under(to, id)) refuse("'" + id + "' cannot be moved inside itself");

    const std::vector<std::string> moved = subtree(elements, id);
    std::map<std::string, xdraft::model::Element> taken;

    for (const std::string& old: moved) {
        touch(elements, changes, old);
        taken.emplace(old, std::move(elements.at(old)));
        elements.erase(old);
    }
    check_free(elements, to);
    add_modules(elements, changes, to);
    for (auto &[old, element]: taken) {
        const std::string next = to + old.substr(id.size());
        xdraft::model::check_id(next);
        touch(elements, changes, next);
        element.id = next;
        elements.emplace(next, std::move(element));
    }

    // The links and the member types follow
    for (auto &[other, element]: elements) {
        for (xdraft::model::Link& link: element.links) {
            if (!taken.contains(link.to)) continue;
            touch(elements, changes, other);
            link.to = to + link.to.substr(id.size());
        }
    }
}

static void remove(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const std::string& id)
{
    (void)existing(elements, id);
    for (const std::string& gone: subtree(elements, id)) {
        touch(elements, changes, gone);
        elements.erase(gone);
    }
    for (auto &[other, element]: elements) {
        const auto dangling = [&](const xdraft::model::Link& l) {return xdraft::model::is_under(l.to, id);}; // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        if (std::ranges::none_of(element.links, dangling)) continue;
        touch(elements, changes, other);
        std::erase_if(element.links, dangling);
    }
}

static void apply_one(xdraft::model::Elements& elements, xdraft::model::Changeset& changes, const xdraft::model::Value& op)
{
    if (!op.is_object()) refuse("an operation must be a table");

    const std::string name = xdraft::model::text_of(op, "op", "operation");
    const std::string id = xdraft::model::text_of(op, "id", "operation");

    if (id.empty()) refuse("an operation needs an 'id'");
    if (name == "add") add(elements, changes, id, op);
    else if (name == "set") set(elements, changes, id, op);
    else if (name == "member_put") member_put(elements, changes, id, op);
    else if (name == "member_remove") member_remove(elements, changes, id, op);
    else if (name == "link") link(elements, changes, id, op);
    else if (name == "unlink") unlink(elements, changes, id, op);
    else if (name == "rename") rename(elements, changes, id, op);
    else if (name == "remove") remove(elements, changes, id);
    else refuse("unknown operation: '" + name + "'");
}

// Sets the new states and drops what did not change in the end
static void close_changes(const xdraft::model::Elements& elements, xdraft::model::Changeset& changes)
{
    for (auto it = changes.begin(); it != changes.end();) {
        const auto now = elements.find(it->first);
        it->second.after = now == elements.end() ? std::nullopt : std::optional<xdraft::model::Element>(now->second);
        if (it->second.before == it->second.after) it = changes.erase(it);
        else ++it;
    }
}

xdraft::model::Changeset xdraft::model::apply_operations(xdraft::model::Elements& elements, const xdraft::model::Value& ops)
{
    xdraft::model::Elements next = elements; // nothing is kept of a refused list
    xdraft::model::Changeset changes;

    if (!ops.is_array()) apply_one(next, changes, ops);
    else {
        std::size_t index = 0;
        try {
            for (const xdraft::model::Value& op: ops) {
                apply_one(next, changes, op);
                ++index;
            }
        } catch (const utils::exception::IException& e) {
            refuse("operation " + std::to_string(index) + ": " + e.info());
        }
    }
    close_changes(next, changes);
    elements = std::move(next);
    return changes;
}

void xdraft::model::apply_changeset(xdraft::model::Elements& elements, const xdraft::model::Changeset& changes, const bool reverse)
{
    for (const auto &[id, change]: changes) {
        const std::optional<xdraft::model::Element>& expected = reverse ? change.after : change.before;
        const auto it = elements.find(id);
        const bool same = expected.has_value() ? (it != elements.end() && it->second == *expected) : it == elements.end();
        if (!same) refuse("'" + id + "' changed meanwhile");
    }
    for (const auto &[id, change]: changes) {
        const std::optional<xdraft::model::Element>& wanted = reverse ? change.before : change.after;
        if (wanted.has_value()) elements.insert_or_assign(id, *wanted);
        else elements.erase(id);
    }
}

xdraft::model::Changeset xdraft::model::changes_between(const xdraft::model::Elements& from, const xdraft::model::Elements& to)
{
    xdraft::model::Changeset changes;

    for (const auto &[id, element]: from) {
        const auto it = to.find(id);
        if (it == to.end()) changes[id] = {element, std::nullopt};
        else if (it->second != element) changes[id] = {element, it->second};
    }
    for (const auto &[id, element]: to)
        if (!from.contains(id)) changes[id] = {std::nullopt, element};
    return changes;
}
