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
##  @file tree.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/ids.hpp"
#include "xdraft/core/view/tree.hpp"
#include <algorithm>
#include <string>
#include <set>

std::vector<xdraft::view::TreeLine> xdraft::view::tree_lines(const xdraft::model::Elements& elements)
{
    std::vector<xdraft::view::TreeLine> lines;
    std::set<std::string, std::less<>> seen;
    std::vector<std::string> ids;

    for (const auto &[id, _]: elements)
        ids.push_back(id);
    std::ranges::sort(ids, xdraft::model::id_before);

    for (const std::string& id: ids) {
        std::size_t depth = 0;
        for (std::size_t end = id.find('/'); ; end = id.find('/', end + 1), ++depth) {
            const std::string part = id.substr(0, end);
            if (seen.insert(part).second) {
                const auto element = elements.find(part);
                const std::string kind = element == elements.end() ? std::string(xdraft::model::MODULE_KIND) : element->second.kind;
                lines.push_back({part, xdraft::model::name_of(part), kind, depth});
            }
            if (end == std::string::npos) break;
        }
    }
    return lines;
}
