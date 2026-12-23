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
##  @file layout.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/model/layout.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <string>
#include <vector>
#include <map>
#include <set>

using Depths = std::map<std::string, std::size_t, std::less<>>;

/*
 * Depth of an element: longest chain of links that ends on it. Depth first without recursion (a model can
 * be a very long chain), a link that closes a cycle is ignored
*/
static Depths depths_of(const xdraft::model::Elements& elements)
{
    std::map<std::string, std::vector<std::string>, std::less<>> targets;
    std::set<std::string, std::less<>> entered;
    std::vector<std::string> order;
    Depths depths;

    for (const auto &[id, element]: elements) {
        if (element.kind == xdraft::model::MODULE_KIND) continue;
        std::vector<std::string>& list = targets[id];
        for (const xdraft::model::Link& link: element.links) {
            const auto it = elements.find(link.to);
            if (it != elements.end() && it->second.kind != xdraft::model::MODULE_KIND && link.to != id) list.push_back(link.to);
        }
    }

    // Post order: every target comes before its sources, but the ones of a cycle
    for (const auto &[root, _]: targets) {
        std::vector<std::pair<std::string, std::size_t>> stack;
        if (!entered.insert(root).second) continue;
        stack.emplace_back(root, 0);
        while (!stack.empty()) {
            const std::string id = stack.back().first;
            const std::vector<std::string>& list = targets.at(id);
            if (stack.back().second == list.size()) {
                order.push_back(id);
                stack.pop_back();
                continue;
            }
            const std::string& next = list[stack.back().second++];
            if (entered.insert(next).second) stack.emplace_back(next, 0);
        }
    }

    // Sources first: the depth of a target follows the one of its sources
    std::set<std::string, std::less<>> placed;
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        placed.insert(*it);
        const std::size_t depth = depths[*it];
        for (const std::string& target: targets.at(*it))
            if (!placed.contains(target)) depths[target] = std::max(depths[target], depth + 1);
    }
    return depths;
}

double xdraft::model::node_height(const xdraft::model::Element& element)
{
    const std::size_t rows = std::min<std::size_t>(element.members.size(), NODE_ROWS);
    const std::size_t more = element.members.size() > NODE_ROWS ? 1 : 0;

    return NODE_HEADER + NODE_ROW * static_cast<double>(rows + more);
}

xdraft::model::Positions xdraft::model::auto_layout(const xdraft::model::Elements& elements, const xdraft::model::Positions& fixed)
{
    std::map<std::size_t, std::vector<std::string>> columns;
    xdraft::model::Positions positions;
    double below = 0;

    for (const auto &[id, position]: fixed) {
        const auto it = elements.find(id);
        if (it == elements.end() || it->second.kind == xdraft::model::MODULE_KIND) continue;
        positions[id] = position;
        below = std::max(below, position.y + xdraft::model::node_height(it->second) + NODE_GAP_Y * 4);
    }

    for (const auto &[id, depth]: depths_of(elements))
        if (!positions.contains(id)) columns[depth].push_back(id);

    // Elements of one module stay together
    for (auto &[depth, ids]: columns) {
        std::ranges::sort(ids, [](const std::string& a, const std::string& b) {
            const std::string first = xdraft::model::module_of(a);
            const std::string second = xdraft::model::module_of(b);
            return first != second ? first < second : a < b;
        });
        double y = below;
        for (const std::string& id: ids) {
            positions[id] = {static_cast<double>(depth) * (NODE_WIDTH + NODE_GAP_X), y};
            y += xdraft::model::node_height(elements.at(id)) + NODE_GAP_Y;
        }
    }
    return positions;
}
