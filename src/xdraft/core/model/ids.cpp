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
##  @file ids.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <cctype>
#include <array>

static constexpr std::size_t NAME_LIMIT = 64;

static bool reserved_on_windows(std::string_view name)
{
    static constexpr std::array<std::string_view, 4> DEVICES = {"con", "prn", "aux", "nul"};
    std::string stem(name.substr(0, name.find('.')));

    std::ranges::transform(stem, stem.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
    if (std::ranges::find(DEVICES, stem) != DEVICES.end()) return true;
    return stem.size() == 4 && (stem.starts_with("com") || stem.starts_with("lpt")) && std::isdigit(static_cast<unsigned char>(stem[3]));
}

bool xdraft::model::valid_name(std::string_view name)
{
    if (name.empty() || name.size() > NAME_LIMIT || name == "_module" || name.ends_with('.')) return false;
    if (!std::isalpha(static_cast<unsigned char>(name.front())) && name.front() != '_') return false;
    for (const char c: name)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '.' && c != '+' && c != '~' && c != '-') return false;
    return !reserved_on_windows(name);
}

bool xdraft::model::valid_id(std::string_view id)
{
    while (true) {
        const std::size_t slash = id.find('/');
        if (!xdraft::model::valid_name(id.substr(0, slash))) return false;
        if (slash == std::string_view::npos) return true; // last segment
        id.remove_prefix(slash + 1);
    }
}

void xdraft::model::check_id(std::string_view id)
{
    if (!xdraft::model::valid_id(id))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "invalid id: '" + std::string(id) + "'");
}

std::string xdraft::model::module_of(std::string_view id)
{
    const std::size_t slash = id.rfind('/');

    return slash == std::string_view::npos ? std::string() : std::string(id.substr(0, slash));
}

std::string xdraft::model::name_of(std::string_view id)
{
    const std::size_t slash = id.rfind('/');

    return std::string(slash == std::string_view::npos ? id : id.substr(slash + 1));
}

std::string xdraft::model::top_module(std::string_view id)
{
    const std::size_t slash = id.find('/');

    return slash == std::string_view::npos ? std::string() : std::string(id.substr(0, slash));
}

bool xdraft::model::is_under(std::string_view id, std::string_view module)
{
    if (module.empty() || id == module) return true;
    return id.size() > module.size() && id.starts_with(module) && id[module.size()] == '/';
}

bool xdraft::model::glob_match(std::string_view glob, std::string_view id)
{
    if (glob.empty()) return id.empty();
    if (glob.starts_with("**")) {
        std::string_view rest = glob.substr(2);
        if (rest.starts_with('/')) rest.remove_prefix(1);
        if (rest.empty()) return true;
        for (std::size_t i = 0; i <= id.size(); ++i)
            if ((i == 0 || id[i - 1] == '/') && xdraft::model::glob_match(rest, id.substr(i))) return true;
        return false;
    }
    if (glob.front() == '*') {
        for (std::size_t i = 0; i <= id.size(); ++i) {
            if (xdraft::model::glob_match(glob.substr(1), id.substr(i))) return true;
            if (i < id.size() && id[i] == '/') break; // '*' stops at the segment
        }
        return false;
    }
    if (id.empty()) return glob == "/**"; // "a/**" also matches "a"
    return glob.front() == id.front() && xdraft::model::glob_match(glob.substr(1), id.substr(1));
}

// '/' sorts first: "a/b" stays next to "a", whatever a sibling like "a-b"
bool xdraft::model::id_before(std::string_view a, std::string_view b)
{
    return std::ranges::lexicographical_compare(a, b, [](const char x, const char y) {
        return (x == '/' ? '\0' : x) < (y == '/' ? '\0' : y);
    });
}
