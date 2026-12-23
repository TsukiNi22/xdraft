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
##  @file graph.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/core/check/graph.hpp"
#include <algorithm>
#include <deque>

/*
 * Tarjan, with an explicit stack: every frame keeps the next edge of its node
*/
std::vector<std::vector<std::string>> xdraft::check::cycles_of(const xdraft::check::Adjacency& graph)
{
    struct Node {
        std::size_t index = 0;
        std::size_t low = 0;
        bool stacked = false;
    };
    struct Frame {
        xdraft::check::Adjacency::const_iterator node;
        std::set<std::string>::const_iterator next;
    };
    std::map<std::string, Node, std::less<>> nodes;
    std::vector<std::vector<std::string>> result;
    std::vector<std::string> component;
    std::vector<Frame> frames;
    std::size_t counter = 0;

    const auto enter = [&](xdraft::check::Adjacency::const_iterator it) { // xstyle: ignore CPP-AUTO (a lambda has no type to write)
        ++counter;
        nodes[it->first] = {counter, counter, true};
        component.push_back(it->first);
        frames.push_back({it, it->second.begin()});
    };

    for (auto root = graph.begin(); root != graph.end(); ++root) {
        if (nodes.contains(root->first)) continue;
        enter(root);
        while (!frames.empty()) {
            Frame& frame = frames.back();
            Node& node = nodes.at(frame.node->first);
            if (frame.next != frame.node->second.end()) {
                const std::string& to = *frame.next++;
                const auto target = graph.find(to);
                if (target == graph.end()) continue; // no edge leaves it: part of no cycle
                const auto known = nodes.find(to);
                if (known == nodes.end()) enter(target);
                else if (known->second.stacked) node.low = std::min(node.low, known->second.index);
                continue;
            }
            const std::string id = frame.node->first;
            const std::size_t low = node.low;
            const bool head = node.low == node.index;
            frames.pop_back();
            if (!frames.empty()) {
                Node& parent = nodes.at(frames.back().node->first);
                parent.low = std::min(parent.low, low);
            }
            if (!head) continue;
            std::vector<std::string> members;
            while (!component.empty()) {
                members.push_back(component.back());
                component.pop_back();
                nodes.at(members.back()).stacked = false;
                if (members.back() == id) break;
            }
            if (members.size() == 1 && !graph.at(id).contains(id)) continue;
            std::ranges::sort(members);
            result.push_back(std::move(members));
        }
    }
    std::ranges::sort(result);
    return result;
}

std::vector<std::string> xdraft::check::cycle_path(const xdraft::check::Adjacency& graph, const std::vector<std::string>& component)
{
    const std::set<std::string> inside(component.begin(), component.end());
    const std::string& start = component.front();
    std::map<std::string, std::string> parent;
    std::deque<std::string> queue = {start};

    // Breadth first: the first edge back to the start closes the shortest cycle
    while (!queue.empty()) {
        const std::string id = queue.front();
        queue.pop_front();
        for (const std::string& to: graph.at(id)) {
            if (!inside.contains(to)) continue;
            if (to == start) {
                std::vector<std::string> path = {start};
                for (std::string at = id; at != start; at = parent.at(at))
                    path.push_back(at);
                path.push_back(start);
                std::ranges::reverse(path);
                return path;
            }
            if (parent.emplace(to, id).second) queue.push_back(to);
        }
    }
    return {start};
}

std::string xdraft::check::path_text(const std::vector<std::string>& path)
{
    std::string text;

    for (const std::string& id: path)
        text += text.empty() ? id : " -> " + id;
    return text;
}
