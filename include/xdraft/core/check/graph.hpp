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
##  @file graph.hpp

File Description:
##  Cycles of a directed graph, without recursion: a model can be a very long chain
\**************************************************************/

#ifndef GRAPH_H
    #define GRAPH_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <string>   // std::string
    #include <vector>   // std::vector
    #include <map>      // std::map
    #include <set>      // std::set

    //----------------------------------------------------------------//
    /* TYPEDEF */

namespace xdraft::check { // namespace start

using Adjacency = std::map<std::string, std::set<std::string>, std::less<>>;

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Every set of nodes that reach each other: size > 1, or a node with an edge to itself
std::vector<std::vector<std::string>> cycles_of(const xdraft::check::Adjacency& graph);
// Shortest cycle from the first node of `component`, ends on its start
std::vector<std::string> cycle_path(const xdraft::check::Adjacency& graph, const std::vector<std::string>& component);
std::string path_text(const std::vector<std::string>& path); // "a -> b -> a"

} // namespace end

#endif /* GRAPH_H */
